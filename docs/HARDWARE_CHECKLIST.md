# Hardware checklist - EH3D-NODE-HMI-GUI

The screen has no API of its own: it reads the EH3D server (port 18200). The automatic part needs no screen and no server.

## Automatic part

```
python tools/selftest.py
python tools/selftest.py --cfg hmi.cfg --server SERVER:18200 --token TOKEN --machine ID
```

It checks every line of the settings file with the rules of the firmware, starts a toy server on this computer and checks that its answers are what the screen expects. With `--server` it asks a real server the same questions using GET only: nothing is started, paused or cancelled. The token can also come from `EH3D_TOKEN` and is never printed. The report `selftest_hmi-gui_<time>.txt` lands in the current folder.

A value in `hmi.cfg` must stand alone on its line: a `#` comment after a value is read as part of the value and the line is rejected. Comments go on their own lines.

## By hand (with the screen and a server running)

| Step | What to do | What must happen | Result |
|---|---|---|---|
| 1 | Power the screen with `hmi.cfg` and `server_host` set | The home page shows the machine and its state within a few seconds | |
| 2 | Unplug the server | The screen says the link is lost and offers no movement; it recovers when the server returns | |
| 3 | Touch Start on a prepared job | A confirmation appears; nothing moves until you confirm | |
| 4 | Touch Pause, then Resume | The job pauses at a safe point and resumes from the same hole | |
| 5 | Touch Stop during a job | The machine stops at once, whatever the screen was showing | |
| 6 | Make the job reach a tool change | The notice sounds (if switched on) and the screen asks for the tool | |
| 7 | Cause a message (a refused move, a job error) | The message is shown in the language of `hmi.cfg` and can be dismissed | |
| 8 | Leave the screen idle | It stays at `brightness_percent`: dimming (`idle_dim_s`) is not done yet | |
| 9 | Turn the unit to portrait | The layout follows (with `orientation = auto`) | |
| 10 | Set `machine_kind = laser` (or `pnp`) and restart | The spindle button and the visual check of the board disappear; the screen never starts a spindle | |
| 11 | Set `server_user` and `server_password` of a real login (and no `token`), restart | The screen logs in as the application `hmi` (the server's audit shows `login` with app `hmi`) and the fleet is read with that login | |
| 12 | Wait until the login is in the last quarter of its life (set a short `session_hours` on the server for the test) | The server's audit shows `session_refresh`; the screen stays connected without a new login | |
| 13 | End the login from the server (`POST /auth/logout` with that token, or close it from another client) | The next request is refused with 401, the screen forgets the token and logs in again on its own | |
| 14 | Give a wrong password | The screen says the refusal in its language (the text of `bad_credentials`); the next try waits 30 s, then 60 s | |
| 15 | Set `server_timeout_s = 1`, then switch the server off | The screen reports no answer within about a second per try, with `server_retries` more tries; a job request is never sent twice | |
| 16 | Make a machine of a plugin (for example a demo or a laser) on the server and latch it | The fleet page shows it with its detail, in red with the warning mark | |
| 17 | With the login of an administrator (`server_user`) open the settings page | The block "Server settings" says the values are read from the server and lists 183 settings in 18 groups with their values; reading the answer (some 250 KB) does not reset the screen or stall the touch | |
| 18 | Use the login of an operator (or only the `token`) and restart | The block shows the copy the screen carries, read only, without values, and says that the server gives its settings to an administrator only | |
| 19 | Set the language to Japanese, then to Chinese | The labels are drawn in that language without boxes | |
| 20 | Put a proxy page or another service on the address of the server | The block shows the copy, nothing is changed and no token goes to the other service | |
| 21 | Set `settings_write = on` and `settings_write_keys = keep_jobs, tasks_enabled`, with an administrator login (`server_user`) and `settings_write = on` in the `server.cfg` of the server; open the settings page | `keep_jobs` and `tasks_enabled` have a pencil; every other row (also one that `settings_write_keys` lists, such as a key of the security page) is read only and says why | |
| 22 | Touch `keep_jobs`, type 5 and then 50 on the numeric pad | 5 is drawn in red and the OK button does nothing; 50 turns OK on; OK closes the pad and asks `Change Finished jobs kept to 50?` with the seconds left; the audit of the server shows no write yet | |
| 23 | Touch the confirm button | The note says it was saved and that it takes effect when the server restarts; the page reads the contract again and the row says what is waiting; `server.cfg` has `keep_jobs = 50` | |
| 24 | Touch `tasks_enabled`, choose the value it already has, then the other one | OK stays off for the value in force and turns on for the other one | |
| 25 | Ask a change and let the question run out, then ask another and touch cancel, then ask another and touch the stop | Nothing is sent in any of the three, the question closes, and the stop still stops the job | |
| 26 | Log in as an operator, then (administrator again) set `settings_write = off` in the `server.cfg` of the server, then switch the server off before the confirm | No pencil for the operator; with the writing off the rows say so and a confirm that is answered with 403 says `Changing settings from a client is off on this server`; with the server off the note says that nothing was sent | |
| 27 | Start a job, then open the page | No row has a pencil while the job runs or waits (`settings_block_running`) | |
| 28 | With `machine_kind = laser` and the id of a laser of the server in `server_machine`, start a job on a laser (a real controller with `laser_grbl_jobs` and a link, or a simulated one) and touch the stop | The server audit shows `laser_emergency_stop`; the machine latches. With a real controller the answer says `controller.sent` true and no red line shows; with a simulated machine or a controller that cannot be reached it says false and the red line "STOP NOT DELIVERED" stays, large, until a stop gets there, and the screen tries the stop again (`stop_retries`) | |
