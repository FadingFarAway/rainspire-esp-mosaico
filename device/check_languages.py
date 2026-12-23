"""Check the board's localized copy and packed fonts without connecting hardware."""
import json
from pathlib import Path
import re
from struct import unpack_from

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "core"
STRING = re.compile(r'"(?:\\.|[^"\\])*"')
FIELD = re.compile(r"%[-+0-9.]*[dsu]")


def rows(filename):
    for line in (CORE / filename).read_text(encoding="utf-8").splitlines():
        if line.lstrip().startswith('{"'):
            yield tuple(map(json.loads, STRING.findall(line)))


def check():
    dialogue = list(rows("locale_dialog.inc"))
    original = list(rows("dialog.inc"))
    assert len(dialogue) == len(original) == 46
    assert [r[0] for r in dialogue] == [r[1] for r in original]
    phrases = list(rows("locale_ui.inc")) + list(rows("locale_world.inc")) + list(rows("languages.cpp"))
    source = {r[0] for r in phrases}
    assert len(source) == len(phrases), "Duplicate translation key"
    for row in phrases + dialogue:
        assert len(row) == 3 and all(row), row
        assert all(FIELD.findall(v) == FIELD.findall(row[0]) for v in row), row

    labels = {"简体中文", "English", "日本語", "语言   /   Language   /   言語"}
    for f in CORE.glob("*.cpp"):
        if f.name == "languages.cpp":
            continue
        for literal in STRING.findall(f.read_text(encoding="utf-8")):
            s = json.loads(literal)
            if any("\u4e00" <= c <= "\u9fff" for c in s):
                assert s in source or s in labels, (f.name, s)
    chars = set("".join("".join(row) for row in phrases + dialogue) + "".join(labels))
    chars.update(chr(i) for i in range(32, 127))
    blob = (ROOT / "assets/rain.bin").read_bytes()
    for key in range(20, 24):
        offset, length = unpack_from("<II", blob, key * 8)
        count, cell = unpack_from("<HH", blob, offset)
        stride = 4 + cell * cell // 2
        assert length == 4 + stride * count
        codes = []
        for i in range(count):
            p = offset + 4 + i * stride
            ch = chr(unpack_from("<H", blob, p)[0])
            assert blob[p + 2] and (ch.isspace() or any(blob[p + 4:p + stride])), (key, ch)
            codes.append(ch)
        assert codes == sorted(set(codes))
        required = set("雨钟塔雨鐘塔Rainspire") if key == 20 else chars - {"\n"}
        assert required <= set(codes), (key, required - set(codes))
    print(f"PASS  {len(phrases)} phrases, {len(dialogue)} voice captions, formats and glyph coverage")


if __name__ == "__main__":
    check()
