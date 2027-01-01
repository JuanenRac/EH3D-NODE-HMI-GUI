#!/usr/bin/env python3
# =============================================================================
# EH3D-NODE-HMI-GUI - tools/test_scripts.py
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
# GPL-3.0-or-later - see LICENSE
# =============================================================================
"""Rules of the scripts that build and test on the computer of a person: a failure is not shown as a pass, and what CI checks is checked here too.

    python -I -m unittest discover -s tools -p "test_scripts.py"
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def read(name: str) -> str:
    return (ROOT / name).read_text(encoding="utf-8").replace("\r\n", "\n")


class ScriptRules(unittest.TestCase):
    def test_the_build_script_ends_with_the_result_of_the_build(self):
        after = read("build.bat").split("\n:end\n", 1)[1]
        self.assertTrue(after.startswith('set "RESULT=%ERRORLEVEL%"\n'), "the result is lost: a broken build shows as a pass")
        self.assertIn("exit /b %RESULT%", after)

    def test_the_local_tests_run_what_ci_runs(self):
        for name in ("test.bat", "test.sh"):
            text = read(name)
            for step in ("third_party_notices.py --check", "changelog_pr_check.py --base", "gen_settings_contract.py --check --against-server",
                         "gen_server_errors.py --check --against-server", "NOT CHECKED"):
                self.assertIn(step, text, name)

    def test_a_test_left_out_is_said(self):
        self.assertRegex(read("tests/CMakeLists.txt"), r"message\(WARNING [^)]*LEFT OUT")


class ExampleRules(unittest.TestCase):
    def test_the_example_offers_only_the_languages_the_screen_takes(self):
        lines = read("hmi.cfg.example").split("\n")
        at = next(i for i, line in enumerate(lines) if line.startswith("language ="))
        self.assertTrue(lines[at - 1].endswith(" en es it de fr pt zh ja"), lines[at - 1])


class SettingsDocRules(unittest.TestCase):
    NO_EFFECT = ("theme", "idle_dim_s", "link_idle_ms", "voice_alerts", "mic_gain_percent", "server_mdns")

    def keys(self):
        return re.findall(r'key == "([a-z0-9_]+)"', read("core/hmi_config.hpp"))

    def test_every_key_the_screen_reads_is_in_the_manual(self):
        manual = read("docs/USER_MANUAL.md")
        self.assertEqual([k for k in self.keys() if not re.search(r"\b%s\b" % k, manual)], [])

    def test_a_key_nothing_uses_says_so(self):
        code = "".join(read(p.relative_to(ROOT).as_posix()) for folder in ("main", "core") for p in sorted((ROOT / folder).glob("*.[ch]pp"))
                       if p.name not in ("hmi_config.hpp", "keyboard.hpp"))
        unused = [k for k in self.keys() if not re.search(r"(?:settings|\bs|\bcfg|g_settings)\.%s\b" % k, code)]
        row = next(line for line in read("docs/USER_MANUAL.md").split("\n") if "without effect yet" in line)
        for key in self.NO_EFFECT:
            self.assertIn(key, unused)
            self.assertIn("`%s`" % key, row)


class VersionToolRule(unittest.TestCase):
    def test_the_version_tool_reads_the_manifest_this_repository_has(self):
        tool = read("bump_manifest_version.py")
        self.assertIn('ROOT / "eh3d.project.json"', tool)
        self.assertNotIn("urtc", tool.lower())
        self.assertTrue((ROOT / "eh3d.project.json").is_file())


class CrashReportRule(unittest.TestCase):
    def test_a_crash_has_a_place_in_the_flash_and_the_other_partitions_do_not_move(self):
        root = Path(__file__).resolve().parent.parent
        rows = [[c.strip() for c in line.split(",")] for line in (root / "partitions.csv").read_text(encoding="utf-8").splitlines() if line.strip() and not line.startswith("#")]
        self.assertEqual([r[0] for r in rows], ["nvs", "otadata", "phy_init", "ota_0", "ota_1", "config", "coredump"])
        self.assertEqual(rows[-1][1:3], ["data", "coredump"])
        sizes = [int(r[4], 16) for r in rows]
        self.assertLessEqual(int(rows[3][3], 16) + sum(sizes[3:]), 16 * 1024 * 1024)
        defaults = (root / "sdkconfig.defaults").read_text(encoding="utf-8").splitlines()
        self.assertIn("CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH=y", defaults)


class ContractCountRule(unittest.TestCase):
    def test_the_counts_of_the_guide_are_the_ones_of_the_copy(self):
        root = Path(__file__).resolve().parent.parent
        table = (root / "core" / "settings_contract_gen.hpp").read_text(encoding="utf-8")
        total = int(re.search(r"kContractCopySettingCount = (\d+);", table).group(1))
        groups = int(re.search(r"kContractCopyGroupCount = (\d+);", table).group(1))
        policy, route, file = (table.count(mark) for mark in ('"policy", "PUT"', '"api", "PUT"', '"file", nullptr'))
        self.assertEqual(policy + route + file, total)
        guide = " ".join((root / "docs" / "SETTINGS_CONTRACT.md").read_text(encoding="utf-8").split())
        for sentence in (f"Of the {total} settings, {file} are set in `server.cfg` only", f"{policy} are the keys of the security page", f"and {route} are keys of `server.cfg` that the server writes",
                         f"the copy has {total} settings in {groups} groups, {policy} through the policy, {route} through the settings route", f"and {file} in the file only",
                         f"the {policy} of the security page"):
            self.assertIn(sentence, guide)
        self.assertEqual(set(re.findall(r"(\d+) of the security page", guide)), {str(policy)})


class DeadRuleCode(unittest.TestCase):
    def test_no_rule_that_the_screen_does_not_use_is_tested_as_if_it_did(self):
        root = Path(__file__).resolve().parent.parent
        core = "".join(p.read_text(encoding="utf-8") for p in sorted((root / "core").glob("*.hpp")))
        for name in ("jog_outcome(", "spindle_ceiling("):
            self.assertNotIn(name, core)


if __name__ == "__main__":
    unittest.main()
