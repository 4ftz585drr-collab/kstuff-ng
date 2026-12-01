#!/usr/bin/env python3
"""Generate and validate 11.60-13.60 kit A53 profiles from paired images."""

from pathlib import Path
import re
import struct

from inspect_fpkg_kit_images import ROOT, FPKG, loads, data, entries, initial_el3_pa, shellcore_path

TARGETS = (("testkit", "FPKG_TARGET_TESTKIT"),
           ("devkit", "FPKG_TARGET_DEVKIT"))
PROFILE = FPKG / "fpkg_msgbuf_profiles.inc"


def array(name, content, length=None):
    length = len(content) if length is None else length
    lines = [f"static const uint8_t {name}[0x{length:x}] = {{"]
    for offset in range(0, len(content), 16):
        lines.append("    " + ", ".join(f"0x{byte:02x}" for byte in
                                    content[offset:offset + 16]) + ",")
    lines.append("};")
    return "\n".join(lines) + "\n"


def ensure_array(path, name, content):
    source = path.read_text()
    found = re.search(r"static const uint8_t " + name +
                      r"\[0x[0-9a-fA-F]+\] = \{([^}]*)\};", source, re.S)
    if found:
        embedded = bytes(int(word, 16) for word in
                         re.findall(r"0x([0-9a-fA-F]{2})", found.group(1)))
        assert embedded == content, name
    else:
        with path.open("a", newline="\n") as out:
            out.write("\n" + array(name, content))


def fw_value(version):
    major, minor = version.split(".")[:2]
    return (int(major, 16) << 24) | (int(minor, 16) << 16)


def inspect(kind, version):
    path = ROOT / "mp4" / kind / version / "a53.elf"
    image = path.read_bytes()
    segments = loads(image)
    (entry, handler), = entries(image, segments, 0x01050030)
    (read_entry, read_handler), = entries(image, segments, 0x01040021)
    (msg_entry, msg_handler), = entries(image, segments, 0x01190201)
    assert read_entry == entry - 0x40 and msg_entry == entry + 0x20, path
    fw = fw_value(version)
    aligned = 0x12000000 <= fw < 0x13000000
    stub = msg_handler + (0xfc if aligned else 0xf8)
    assert data(image, segments, handler, 8) == bytes.fromhex(
        "ff4306d1fd7b13a9"), path
    call = struct.unpack("<I", data(image, segments, handler + 0x24, 4))[0]
    assert call >> 26 == 0x25, path
    disp = call & 0x3ffffff
    if disp & 0x2000000:
        disp -= 0x4000000
    helper = handler + 0x24 + 4 * disp
    worker = (0x123688 if fw == 0x11600000 else 0x124688) if kind == "devkit" \
             else (0x122608 if fw == 0x11600000 else 0x123608)
    segment = next(p for p in segments if p[1] & 1 and p[3] <= worker and
                   p[3] + p[5] + 0x68 <= worker and
                   worker + 0x390 + 0x8c <= (p[3] + p[6] + 0xfff) & ~0xfff)
    assert segment, path
    for va in (worker - 0x68, worker, worker + 0x390 - 1,
               entry + 0x18, handler, helper):
        assert initial_el3_pa(image, segments, va) == va + 0x87f00000, \
            (kind, version, hex(va))
    code = data(image, segments, handler - 0x68, 0x180)
    restore = data(image, segments, handler - (0x68 if aligned else 0x6c),
                   0x1dc if aligned else 0x1e0)
    assert handler - (0x68 if aligned else 0x6c) + len(restore) == msg_handler
    stock = data(image, segments, stub - 0x28, 0x808)
    assert stock[:8] != bytes(8), path
    # Keep the existing stock group shared only when the bytes really match.
    return fw, worker, entry, handler, msg_handler, read_handler, helper, stub, code, restore


def main():
    retail_versions = ("11.60", "12.00", "12.02", "12.20", "12.40",
                       "12.60", "12.70", "13.00", "13.20", "13.40",
                       "13.42", "13.60", "14.00", "14.10")
    retail = {fw_value(version): inspect("retail", version)
              for version in retail_versions}
    assert len(retail) == 14, len(retail)
    kit = {}
    reference = {}
    for kind, target in TARGETS:
        for folder in (ROOT / "mp4" / kind).iterdir():
            if not folder.is_dir() or fw_value(folder.name) < 0x11600000 or \
               fw_value(folder.name) > 0x13600000 or \
               not shellcore_path(kind, folder.name).is_file():
                continue
            profile = inspect(kind, folder.name)
            fw = profile[0]
            if fw in kit.get(kind, {}):
                raise ValueError(f"duplicate kit firmware: {kind} {folder.name}")
            kit.setdefault(kind, {})[fw] = profile
            group = "1160" if fw == 0x11600000 else \
                    "1200" if fw < 0x13000000 else "13plus"
            key = (kind, group)
            if key in reference:
                assert profile[-2:] == reference[key], (kind, folder.name)
            else:
                reference[key] = profile[-2:]
    # Retail and testkit share hook bytes; devkit has one reviewed group each.
    for group, version in (("1160", "11.60"), ("1200", "12.00"),
                           ("13plus", "13.60")):
        retail_image = (ROOT / "mp4" / "retail" / version / "a53.elf").read_bytes()
        segments = loads(retail_image)
        (_, handler), = entries(retail_image, segments, 0x01050030)
        aligned = group == "1200"
        expected = (data(retail_image, segments, handler - 0x68, 0x180),
                    data(retail_image, segments,
                         handler - (0x68 if aligned else 0x6c),
                         0x1dc if aligned else 0x1e0))
        assert reference[("testkit", group)] == expected, group
    for group in ("1160", "1200", "13plus"):
        code, restore = reference[("devkit", group)]
        code_name = f"fpkg_msgbuf_{'1360' if group == '13plus' else group}_devkit_code_stock"
        code_file = FPKG / "fpkg_msgbuf_code_stock.inc"
        ensure_array(code_file, code_name, code)
        restore_name = f"fpkg_msgbuf_restore_stock_{'1360' if group == '13plus' else group}_devkit"
        ensure_array(FPKG / "fpkg_msgbuf_restore_stock.inc", restore_name,
                     restore)
    lines = ["/* Exact MP4-backed addresses for retail, testkit and devkit. */"]
    for fw in sorted(retail.keys() | kit["testkit"].keys() | kit["devkit"].keys()):
        if fw >= 0x14000000:
            lines.append("#if FPKG_ENABLE_FW_14_PLUS")
        if fw in retail:
            _, worker, entry, handler, msg, read, helper, stub, _, _ = retail[fw]
            lines.append(
                f"    FPKG_MSGBUF_ENTRY(0x{fw:08x}U, FPKG_TARGET_RETAIL, "
                f"0x{stub + 0x87f00000:x}ULL, 0x{worker:x}ULL, "
                f"0x{entry:x}ULL, 0x{handler:x}ULL, 0x{msg:x}ULL, "
                f"0x{read:x}ULL, 0x{helper:x}ULL)")
        for kind, target in TARGETS:
            if fw not in kit[kind]:
                continue
            _, worker, entry, handler, msg, read, helper, stub, _, _ = kit[kind][fw]
            lines.append(
                f"    FPKG_MSGBUF_ENTRY(0x{fw:08x}U, {target}, "
                f"0x{stub + 0x87f00000:x}ULL, "
                f"0x{worker:x}ULL, 0x{entry:x}ULL, 0x{handler:x}ULL, "
                f"0x{msg:x}ULL, 0x{read:x}ULL, 0x{helper:x}ULL)")
        if fw >= 0x14000000:
            lines.append("#endif")
    lines += [""]
    PROFILE.write_text("\n".join(lines), newline="\n")
    print(f"validated {len(kit['testkit'])} testkit and {len(kit['devkit'])} devkit profiles")


if __name__ == "__main__":
    main()
