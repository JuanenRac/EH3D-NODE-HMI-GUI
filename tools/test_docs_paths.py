# =============================================================================
# EH3D-NODE-HMI-GUI - tools/test_docs_paths.py
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
# GPL-3.0-or-later - see LICENSE
# =============================================================================
"""A file of this repository that a document or a script names must exist."""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# a path under one of the folders of the sources, with an extension; not one inside a longer path (another repository, a URL, a build folder)
CITED = re.compile(r"(?<![\w./\\-])((?:core|main|tools|tests|docs|profiles|locales)[/\\][\w/\\.-]*\w\.[A-Za-z]{1,5})(?![\w/\\])")

# files of EH3D-SERVER that the documents of this screen name as such
OF_THE_SERVER = {"docs/CLIENT_SYNC.md", "docs/DEPLOY.md", "docs/settings-contract.json"}


def documents():
    found = list(ROOT.glob("README*.md")) + list((ROOT / "docs").glob("*.md"))
    return sorted(found + list(ROOT.glob("*.bat")) + list(ROOT.glob("*.sh")))


def missing(text):
    return sorted({m.group(1) for m in CITED.finditer(text) if m.group(1) not in OF_THE_SERVER and not (ROOT / m.group(1).replace("\\", "/")).is_file()})


class CitedPaths(unittest.TestCase):
    def test_the_check_finds_a_file_that_is_not_there(self):
        self.assertEqual(missing("run `tools\\build_node.sh`, then core/hmi_config.hpp; see EH3D-COMMON/tools/other.py"), ["tools\\build_node.sh"])

    def test_every_cited_file_exists(self):
        bad = {d.relative_to(ROOT).as_posix(): missing(d.read_text(encoding="utf-8")) for d in documents()}
        self.assertEqual({k: v for k, v in bad.items() if v}, {})


if __name__ == "__main__":
    unittest.main()
