#!/usr/bin/env python3
# =============================================================================
# EH3D-NODE-HMI-GUI - tools/test_app_main_rules.py
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
# GPL-3.0-or-later - see LICENSE
# =============================================================================
"""Rules of main/app_main.cpp that no host test of the core can see, read from the source.

main/app_main.cpp joins the core to the tasks of the firmware and only ESP-IDF compiles it. Two rules keep a stop from being held back there:

* no request to the server is made while the lock that the task of the stop needs (`g_lock`) is taken: a slow server would delay the stop and freeze the screen;
* an order of the job (create, start, resume, tool changed) carries the count of stops of the moment it was asked, and the task of the link does not send it, nor try it again, after a later stop.

    python -I -m unittest discover -s tools -p "test_app_main_rules.py"
"""
import re
import unittest
from pathlib import Path

SOURCE = Path(__file__).resolve().parent.parent / "main" / "app_main.cpp"
ORDERS = ("Create", "Start", "Confirm", "ResumeFrom", "Release")


def code() -> str:
    """The source without comments, so a comment cannot satisfy or break a rule."""
    text = SOURCE.read_text(encoding="utf-8").replace("\r\n", "\n")
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"(?m)//[^\n\"]*$", "", text)


def function_body(text: str, signature: str) -> str:
    start = text.index(signature)
    depth = 0
    for i in range(text.index("{", start), len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[start:i + 1]
    raise AssertionError("the body of " + signature + " does not close")


class LockRule(unittest.TestCase):
    def test_no_request_to_the_server_is_made_with_the_lock_taken(self):
        held = False
        bad = []
        for number, line in enumerate(code().split("\n"), 1):
            for match in re.finditer(r"xSemaphoreTake\(g_lock|xSemaphoreGive\(g_lock|srvlink::call\(", line):
                word = match.group(0)
                if word.startswith("xSemaphoreTake"):
                    held = True
                elif word.startswith("xSemaphoreGive"):
                    held = False
                elif held:
                    bad.append(line.strip())
        self.assertEqual(bad, [], "a request is made while g_lock is taken: the stop waits for the server")


class SimulatedMarkRule(unittest.TestCase):
    def test_the_mark_of_a_model_follows_the_machine_of_the_screen(self):
        ui = (SOURCE.parent / "ui.cpp").read_text(encoding="utf-8").replace("\r\n", "\n")
        fleet = function_body(ui, "void show_fleet(")
        self.assertIn("hmi::machine_is_simulated(fleet, s.server_machine)", fleet)
        self.assertIn("lv_obj_remove_flag(g_sim_mark, LV_OBJ_FLAG_HIDDEN)", fleet)


class FreeMemoryRule(unittest.TestCase):
    def test_settings_shows_the_free_memory_read_when_the_page_opens(self):
        ui = (SOURCE.parent / "ui.cpp").read_text(encoding="utf-8").replace("\r\n", "\n")
        self.assertIn("hmi::free_memory_text(esp_get_free_heap_size(), g_about_lang)", function_body(ui, "void show_about("))
        self.assertIn("if (idx == 4) show_about();", function_body(ui, "void show_page("))


class StopWiringRule(unittest.TestCase):
    def setUp(self):
        self.text = code()

    def test_a_touch_is_stamped_with_the_count_of_stops(self):
        post = function_body(self.text, "static void post(")
        self.assertRegex(post, r"stops\s*=\s*g_stop_latch\.count\(\)")

    def test_every_order_of_the_job_that_is_queued_carries_a_stamp(self):
        queued = 0
        for match in re.finditer(r"ServerJob (\w+);(.*?)queue_job\(\1\)", self.text, flags=re.S):
            name, between = match.group(1), match.group(2)
            what = re.findall(name + r"\.what = ServerJob::Do::(\w+)", between)
            if what and not any(w in ORDERS for w in what):
                continue  # a reading, a jog (it has its own halt) or a check: not an order of the job
            queued += 1
            self.assertRegex(between, r"\b" + name + r"\.stops = ", "an order of the job is queued with no stamp of the stops:\n" + between)
        self.assertGreaterEqual(queued, 3)

    def test_the_task_of_the_link_drops_an_order_that_waited_through_a_stop(self):
        task = function_body(self.text, "static void link_task(")
        drop = task.index("is_job_order(job.what) && g_stop_latch.asked_since(job.stops)")
        self.assertLess(drop, task.index("g_flow.start_request()"), "the stop is looked at after the request of the order is made")
        self.assertRegex(task, r"srvlink::call\(g_settings, req, r, error, 0, -1, \"\", nullptr, stopped\)", "a try after a failed connection does not look at the stop")


class PauseRule(unittest.TestCase):
    def test_a_pause_does_not_wait_in_the_queue_of_the_link(self):
        text = code()
        self.assertNotIn("ServerJob::Do::Pause", text)
        task = function_body(text, "static void pause_task(")
        self.assertRegex(task, r"g_flow\.pause_request\(\)")
        self.assertRegex(task, r"srvlink::call\(g_settings, req, r, error, 1500\)")
        self.assertRegex(function_body(text, "static void run_action("), r"xTaskNotifyGive\(g_pause_task\)")
        self.assertRegex(text, r'xTaskCreate\(pause_task, "pause"')


class QueueRule(unittest.TestCase):
    def test_every_order_for_the_link_goes_through_the_function_that_tells_when_it_does_not_fit(self):
        text = code()
        helper = function_body(text, "static bool queue_job(")
        self.assertRegex(helper, r"note\(hmi::ScreenNote::Busy\)")
        self.assertEqual(text.count("xQueueSend(g_to_server"), 1, "an order is queued with its result not looked at")
        self.assertRegex(text, r"!queue_job\(job\) && job\.what == ServerJob::Do::Inspect", "a check that did not fit stays as running")


class CardRule(unittest.TestCase):
    def test_a_file_of_the_card_is_read_by_its_own_task_with_no_lock_taken(self):
        text = code()
        task = function_body(text, "static void card_task(")
        self.assertIn("board::sd_read(file, text", task)
        held = False
        for match in re.finditer(r"xSemaphoreTake\(g_lock|xSemaphoreGive\(g_lock|board::sd_read\(", task):
            if match.group(0).startswith("xSemaphore"):
                held = match.group(0).startswith("xSemaphoreTake")
            else:
                self.assertFalse(held, "the card is read with g_lock taken")
        case = text[text.index("case ui::What::OpenCard:"):text.index("case ui::What::ToggleTool:")]
        self.assertNotIn("sd_read", case, "the application task reads the card: the screen and the stop wait for it")


class CardParseRule(unittest.TestCase):
    def test_the_file_of_the_card_is_gone_through_before_the_lock_is_taken(self):
        task = function_body(code(), "static void card_task(")
        parse = task.index("Workflow::tools_of(")
        between = task[task.index("board::sd_read("):parse]
        self.assertNotIn("xSemaphoreTake(g_lock", between)
        self.assertIn("g_flow.choose(file, text, why, summary)", task[parse:])


class SettingsWhileBusyRule(unittest.TestCase):
    def test_a_job_of_another_program_blocks_a_change_of_a_setting_also_at_the_confirmation(self):
        text = code()
        self.assertEqual(len(re.findall(r"shown_role, state\.armed \|\| machine_busy", text)), 3)
        confirm = text[text.index("case ui::What::Confirm:"):text.index("hmi::take_write(")]
        self.assertRegex(confirm, r"settings_block_running && \(state\.armed \|\| machine_busy\)")


class OldPlaceRule(unittest.TestCase):
    def test_the_panel_uses_the_age_of_the_data_and_is_drawn_again_when_it_changes(self):
        text = code()
        self.assertIn("v.pos_known = hmi::jog_place_shown(g_jog->known(), g_data_old)", text)
        self.assertRegex(text, r"g_data_old = state\.stale;\s*refresh_jog\(\)")


class RoundRule(unittest.TestCase):
    def test_the_loop_runs_the_round_the_host_tests_run(self):
        text = code()
        self.assertRegex(text, r"if \(hmi::gate_round\(gate, \{wired, pressed, machine_busy, state\.armed, board::now_ms\(\)\}\)\) request_stop\(\);")
        for call in ("gate.hardware_stop(", "gate.link(", "gate.tick(", "gate.take_stop_edge("):
            self.assertNotIn(call, text, "a step of the round is done outside core/loop_round.hpp, where no test sees its order")


class SpindleButtonRule(unittest.TestCase):
    def test_a_button_that_cannot_send_is_greyed_out(self):
        ui = (SOURCE.parent / "ui.cpp").read_text(encoding="utf-8").replace("\r\n", "\n")
        made = re.findall(r"icon_button\([^;]*&g_spindle_action[^;]*\);", ui)
        self.assertEqual(len(made), 2)
        self.assertNotRegex(ui, r"remember_move\(icon_button\([^;]*&g_spindle_action")
        self.assertEqual(ui.count("if (hmi::controls_for(s.machine).spindle_order) remember_move(spin); else unavailable(spin);"), 2)


class HeadReadRule(unittest.TestCase):
    def test_a_head_that_could_not_be_read_is_not_taken_for_no_head(self):
        self.assertIn("hmi::head_after_reading(answered, nr.status, nr.body, g_settings.server_machine)", function_body(code(), "static void link_task("))


class RestartRule(unittest.TestCase):
    def test_a_start_after_a_fault_is_said_on_the_screen(self):
        text = code()
        for reason in ("ESP_RST_PANIC", "ESP_RST_INT_WDT", "ESP_RST_TASK_WDT", "ESP_RST_WDT", "ESP_RST_BROWNOUT"):
            self.assertIn("case " + reason + ":", function_body(text, "static hmi::Restart restart_of("))
        main = function_body(text, 'extern "C" void app_main()')
        self.assertIn("ui::set_restart(restart);", main)
        self.assertIn("set_note(hmi::restart_text(restart, g_settings.language));", main)


class NetworkStoreRule(unittest.TestCase):
    def test_a_network_that_was_not_written_is_not_told_as_saved(self):
        net = (SOURCE.parent / "screen_net.cpp").read_text(encoding="utf-8").replace("\r\n", "\n")
        save = function_body(net, "hmi::net::Credentials save(")
        self.assertIn("nvs_commit(h) == ESP_OK", save)
        self.assertIn("return stored ? r : hmi::net::Credentials::NotStored;", save)


class StopPinRule(unittest.TestCase):
    def test_the_stop_input_is_read_on_the_pin_of_the_settings(self):
        self.assertIn("read_hardware_stop(g_settings.hw_stop_gpio,", code())


class PinRule(unittest.TestCase):
    def test_the_pinned_key_is_written_once_and_not_by_each_request(self):
        link = (SOURCE.parent / "server_link.cpp").read_text(encoding="utf-8").replace("\r\n", "\n")
        self.assertEqual(re.findall(r"g_pin = ([^;]+);", link), ["pin"])
        self.assertIn("srvlink::set_pin(g_settings.server_pin)", code())


if __name__ == "__main__":
    unittest.main()
