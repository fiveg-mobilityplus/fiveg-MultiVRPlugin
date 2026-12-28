"""檢查文件的連結、錨點、圖片與頁面格式。只需要 Python 3，不需安裝套件。

用法（在 repo 任一位置）：
    python <文件根目錄>/check-docs.py              檢查 repo 內的連結與格式
    python <文件根目錄>/check-docs.py --external   同時檢查外部網址

本檔在 Unreal 與 Unity repo 內容相同，修改時請兩邊一起更新。
"""
import os
import re
import sys
import urllib.error
import urllib.parse
import urllib.request
import xml.etree.ElementTree as ET
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

DOCS = Path(__file__).resolve().parent
ROOT = DOCS.parent
SHARED = (
    "system installation headset multiplayer delivery troubleshooting "
    "api events slam xr-performance example"
).split()
# 需要登入、會擋自動檢查，或只供程式使用的網址：不視為錯誤，請人工開啟確認。
MANUAL = (
    "https://github.com/EpicGames/",
    "https://www.unrealengine.com/",
    "https://package.openupm.com",
)

errors = []


def rel(path):
    return path.relative_to(ROOT).as_posix()


def read(path):
    text = path.read_text(encoding="utf-8-sig")
    return re.sub(r"^[ >]*```.*?^[ >]*```", "", text, flags=re.S | re.M)


def slug(heading):
    heading = re.sub(r"<[^>]+>", "", heading)
    heading = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading)
    heading = re.sub(r"[`*]", "", heading).strip().lower()
    return "".join(c for c in heading if c.isalnum() or c in " -_").replace(" ", "-")


def anchors(path):
    text = read(path)
    found = set(re.findall(r'(?:id|name)="([^"]+)"', text))
    count = {}
    for match in re.finditer(r"^#{1,6}\s+(.+?)\s*$", text, re.M):
        base = slug(match[1])
        n = count.get(base, 0)
        count[base] = n + 1
        found.add(f"{base}-{n}" if n else base)
    return found


def exists_exact(path):
    """逐層比對實際檔名。Windows 不分大小寫，但 GitHub 會分。"""
    if not path.exists() or not path.is_relative_to(ROOT):
        return False
    current = ROOT
    for part in path.relative_to(ROOT).parts:
        if part not in {child.name for child in current.iterdir()}:
            return False
        current = current / part
    return True


def find_links(text):
    links = re.findall(r"\]\(\s*<([^>]+)>", text)
    links += re.findall(r"\]\(\s*([^)<\s]+)", text)
    links += re.findall(r"^\s*\[[^\]]+\]:\s*<?([^\s>]+)", text, re.M)
    links += [a or b for a, b in re.findall(r"(?:src|href)=(?:\"([^\"]+)\"|'([^']+)')", text)]
    return links


def check_url(url):
    request = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    for _ in range(2):
        try:
            with urllib.request.urlopen(request, timeout=20):
                return None
        except urllib.error.HTTPError as err:
            return f"HTTP {err.code}"
        except OSError as err:
            reason = str(err)
    return reason


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    guide = sorted((DOCS / "guide").glob("*.md"))
    pages = [ROOT / "README.md", DOCS / "CONTRIBUTING.md", *guide]
    pages += sorted((ROOT / "Plugins" / "MultiVR").glob("*.md"))
    extra = [p for p in [ROOT / "CHANGELOG.md"] if p.exists()]
    extra += sorted((ROOT / ".claude" / "skills" / "install-multivr-sdk").glob("*.md"))
    used, urls = set(), {}

    for name in SHARED:
        if not (DOCS / "guide" / f"{name}.md").exists():
            errors.append(f"缺少共用頁面：guide/{name}.md")

    for page in pages + extra:
        text = read(page)
        # 內文以反引號提到的文件路徑也要存在（給 AI agent 的指引常用這種寫法）。
        for name in re.findall(r"`((?:docs|Documentation~)/[\w./-]+\.md)`", text):
            if name.startswith(DOCS.name + "/") and not exists_exact(ROOT / name):
                errors.append(f"{rel(page)}：找不到 {name}")
        links = find_links(text)
        for url in re.findall(r"https?://[^\s)>\"'`，。）]+", text):
            if "<" not in url:  # 含 <版本> 這類佔位文字的不是真的網址
                urls.setdefault(url, rel(page))
        for link in links:
            if link.startswith(("http://", "https://", "mailto:")):
                continue
            target, _, anchor = urllib.parse.unquote(link).partition("#")
            path = Path(os.path.abspath(page.parent / target)) if target else page
            used.add(path)
            if not exists_exact(path):
                errors.append(f"{rel(page)}：找不到 {link}")
            elif anchor and path.suffix == ".md" and anchor not in anchors(path):
                errors.append(f"{rel(page)}：錨點不存在 {link}")
        if re.search(r"!\[\]\(|<img(?![^>]*alt=\"[^\"])", text):
            errors.append(f"{rel(page)}：圖片缺少替代文字")
        if page in extra:
            continue
        level = 0
        for match in re.finditer(r"^(#{1,6})\s", text, re.M):
            if len(match[1]) > level + 1:
                errors.append(f"{rel(page)}：標題跳級（{match[0].strip()}）")
            level = len(match[1])

    for page in guide:
        if page.read_text(encoding="utf-8-sig").count("](../../README.md#目錄)") < 2:
            errors.append(f"{rel(page)}：頁首與頁尾都要有返回首頁的連結")
        if page.resolve() not in used:
            errors.append(f"{rel(page)}：沒有任何頁面連到它")

    for image in (DOCS / "images").rglob("*.*"):
        if image.resolve() not in used:
            errors.append(f"{rel(image)}：沒有被使用")
        if image.stat().st_size == 0:
            errors.append(f"{rel(image)}：檔案是空的")
        elif image.suffix == ".svg":
            try:
                svg = ET.parse(image).getroot()
            except ET.ParseError as err:
                errors.append(f"{rel(image)}：SVG 語法錯誤（{err}）")
                continue
            for tag in ("title", "desc"):
                if not (svg.findtext("{http://www.w3.org/2000/svg}" + tag) or "").strip():
                    errors.append(f"{rel(image)}：SVG 缺少 {tag}")

    if "--external" in sys.argv:
        manual = [u for u in urls if u.startswith(MANUAL)]
        auto = [u for u in urls if u not in manual]
        with ThreadPoolExecutor(8) as pool:
            for url, problem in zip(auto, pool.map(check_url, auto)):
                if problem:
                    errors.append(f"{urls[url]}：{url}（{problem}）")
        for url in manual:
            print(f"請人工確認：{url}")

    for error in errors:
        print("錯誤", error)
    print(f"檢查 {len(pages)} 頁，{len(errors)} 個錯誤")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
