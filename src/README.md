# The code

**English** · [Português](README.pt.md)

This builds **a single .dll**. The name of the file chooses what is on: `Radar-Tools.dll` switches on almost everything at the same time, `Runway-Sequence.dll` only the tower strips, and so on. That is why the code is the same in all the projects.

## Adding it to the package of a vACC

Everything in one file, with no installer: [Radar-Tools-codigo.zip](https://github.com/pmlgdfp/Radar-Tools/raw/main/download/Radar-Tools-codigo.zip). It has `Radar-Tools.dll`, the only thing that the package needs, and this code. The name of the .dll must not change. The lines for the TopSky and Ground Radar settings are in the [README](https://github.com/pmlgdfp/Radar-Tools/blob/main/README.md#lines-of-the-settings).

## Building it

1. Python 3 with `pip install ziglang`.
2. The file `EuroScopePlugIn.h` (EuroScope plug-in development files) in the folder `src/inc`.
3. `bash src/build.sh Radar-Tools`

## Where everything is

The main file is [`lpfr.cpp`](lpfr.cpp): it joins all the parts and receives the clicks, the commands and the drawing calls from EuroScope. `rt.cpp` has the basic functions that normally come with the compiler, and the folder `lib` lists the EuroScope and Windows functions that are used.

### Core

| File | What it is |
|---|---|
| [`core/parts.h`](core/parts.h) | The name of the .dll chooses which parts are on. The table of names is here. |
| [`core/globals.h`](core/globals.h) | Common data, and the logic of the Lost List. |
| [`core/win32.h`](core/win32.h) | The Windows declarations used by the plug-in. |
| [`core/version.h`](core/version.h) | If there is a newer version in the same folder, it loads that one. |
| [`core/window_positions.h`](core/window_positions.h) | Saves the position and the size of the windows. |
| [`core/window_style.h`](core/window_style.h) | The look of the windows: title bar, frames and scroll bar. |
| [`core/topsky_hooks.h`](core/topsky_hooks.h) | Links to TopSky and Ground Radar, without changing their files. |
| [`core/aircraft_speed.h`](core/aircraft_speed.h) | Works out the indicated speed, the Mach number and the pressure set by the pilot. |
| [`core/primary_frequency.h`](core/primary_frequency.h) | On connecting, marks the frequency of the position as primary. |
| [`core/shared_values.h`](core/shared_values.h) | Sends the changes to the other controllers who have the plug-in. |
| [`core/export.h`](core/export.h) | Writes the data shown by the separate programs. |
| [`core/local_server.h`](core/local_server.h) | Listens to the orders of those programs. Only on this computer (127.0.0.1). |

### Mouse and keyboard

| File | What it is |
|---|---|
| [`controls/mouse.h`](controls/mouse.h) | Zooming, dragging the map and opening the Radar Menu with the mouse. |
| [`controls/list_wheel.h`](controls/list_wheel.h) | The mouse wheel scrolls the open EuroScope lists. |
| [`controls/keys.h`](controls/keys.h) | The F keys as on a radar keyboard. |

### Lists

| File | What it is |
|---|---|
| [`lists/list_style.h`](lists/list_style.h) | The drawing and the menus of the lists. |
| [`lists/list_windows.h`](lists/list_windows.h) | Departure List, Uncontrolled List, Traffic Management List, Lost List, clock and Extended Label. |
| [`lists/auto_clearance.h`](lists/auto_clearance.h) | Squawk and level already given to the departures. |

### Aircraft and labels

| File | What it is |
|---|---|
| [`labels/aircraft.h`](labels/aircraft.h) | Everything that the label and the Extended Label show about an aircraft. |
| [`labels/label_layout.h`](labels/label_layout.h) | The spaces and the arrows of the label. |
| [`labels/always_callsign.h`](labels/always_callsign.h) | The callsign always visible. |
| [`labels/callsign_star.h`](labels/callsign_star.h) | Removes the * that appears after the callsign. |
| [`labels/entry_triangle.h`](labels/entry_triangle.h) | The triangle after the level: where the flight enters the sector. |
| [`labels/level_fields.h`](labels/level_fields.h) | Puts that triangle in the level fields of the label. |
| [`labels/cpdlc_state.h`](labels/cpdlc_state.h) | Who is connected by CPDLC. |
| [`labels/cpdlc_frame.h`](labels/cpdlc_frame.h) | The CPDLC frame around the callsign. |

### Aircraft beyond range

| File | What it is |
|---|---|
| [`traffic/beyond_range.h`](traffic/beyond_range.h) | The aircraft that EuroScope no longer sees, from the public data of the network. |
| [`traffic/drawing.h`](traffic/drawing.h) | The drawing of those aircraft. |
| [`traffic/landed.h`](traffic/landed.h) | When an arrival lands, hands it over to GND or stops tracking it. |

### Routes

| File | What it is |
|---|---|
| [`routes/prediction.h`](routes/prediction.h) | The predicted route, with vectors and directs. |
| [`routes/vectors.h`](routes/vectors.h) | The vectors drawn with the mouse. |
| [`routes/directs.h`](routes/directs.h) | The point each aircraft is flying direct to. |
| [`routes/star_points.h`](routes/star_points.h) | The points of the STAR, read from the sector file. |
| [`routes/route.h`](routes/route.h) | The route and the flight plan of the aircraft beyond range. |
| [`routes/vfr.h`](routes/vfr.h) | The route of the VFR flights through the reporting points. |

### Maps

| File | What it is |
|---|---|
| [`map/second_radar.h`](map/second_radar.h) | The window of the second radar. |
| [`map/topsky_map.h`](map/topsky_map.h) | Reads the TopSky maps and the sector file to draw them on the second radar. |
| [`map/app_window.h`](map/app_window.h) | The APP window, on the ground radar. |
| [`map/app_menus.h`](map/app_menus.h) | The menus of the labels of that window. |
| [`map/area_numbers.h`](map/area_numbers.h) | The numbers of the areas grow with the zoom. |

### Tower and ground

| File | What it is |
|---|---|
| [`tower/sequence.h`](tower/sequence.h) | The rules of the strips: who enters, when it leaves and in what order. |
| [`tower/rwy_sequence.h`](tower/rwy_sequence.h) | The RWY Sequence window. |
| [`tower/line_up_behind.h`](tower/line_up_behind.h) | Line up behind: the departure that waits for the arrival (or the departure) ahead of it to pass. |
| [`tower/ground_states.h`](tower/ground_states.h) | The strips and the states of Ground Radar: LINE UP, TAXI and TAKE OFF, which it uses in the runway alerts. |
| [`tower/stand_for_all.h`](tower/stand_for_all.h) | The stand of a flight that another controller has assumed can be changed too. |
| [`tower/dep_sequence.h`](tower/dep_sequence.h) | The rules of the DEP Sequence. |
| [`tower/dep_sequence_window.h`](tower/dep_sequence_window.h) | The DEP Sequence window. |
| [`tower/sid_menu.h`](tower/sid_menu.h) | The list that opens when the SID of a strip is clicked: the SIDs of the runway, RWY HDG and the route. |
| [`tower/runway_state.h`](tower/runway_state.h) | Who is on the runway. |
| [`tower/ctot_network.h`](tower/ctot_network.h) | The CTOT of the network (vIFF), once a minute. |
| [`tower/strip_areas.h`](tower/strip_areas.h) | Who moves which strips: GND below, TWR above. |
| [`tower/strip_letter.h`](tower/strip_letter.h) | The cell to type a letter on the strip. |
| [`tower/strip_sync.h`](tower/strip_sync.h) | The same strips on all the controllers. |
| [`tower/dep_arr_list.h`](tower/dep_arr_list.h) | The DEP / ARR List. |
| [`tower/window_fit.h`](tower/window_fit.h) | Arranges the windows without covering the map. |
| [`tower/slots.h`](tower/slots.h) | The take-off slots (CTOT) of Faro. |

### Other windows

| File | What it is |
|---|---|
| [`windows/messages.h`](windows/messages.h) | Collects all the text messages. |
| [`windows/message_window.h`](windows/message_window.h) | The Message Window. |
| [`windows/weather.h`](windows/weather.h) | METAR and TAF: where they come from and when they change. |
| [`windows/metar_notam_boxes.h`](windows/metar_notam_boxes.h) | The METAR and NOTAM boxes. |
| [`windows/notams.h`](windows/notams.h) | The NOTAM of the airports. |
| [`windows/atis.h`](windows/atis.h) | The text of the ATIS. |
| [`windows/atis_window.h`](windows/atis_window.h) | The ATIS window. |
| [`windows/full_screen.h`](windows/full_screen.h) | The full screen and the message bar at the bottom. |
| [`windows/sensors.h`](windows/sensors.h) | The sensors of the Sensor Status. |

### Alerts

| File | What it is |
|---|---|
| [`alerts/conflict.h`](alerts/conflict.h) | Shows the TopSky conflict alert on the label. |
| [`alerts/conflict_all.h`](alerts/conflict_all.h) | Works out the alert for the aircraft that TopSky does not see. |

### Files and settings

| File | What it is |
|---|---|
| [`setup/vacc_files.h`](setup/vacc_files.h) | The lines that some parts add to the files of the vACC. It keeps a copy first. |
| [`setup/lpfr_tma.h`](setup/lpfr_tma.h) | The position LPFR_U_APP (Faro TMA). Only in LPFR-TMA.dll and in the complete package. |
| [`setup/first_run.h`](setup/first_run.h) | Prepares the files of Faro. Only in the complete package. |
| [`setup/startup.h`](setup/startup.h) | Keeps the profiles the same. Only in the complete package. |
| [`setup/rename.h`](setup/rename.h) | Changes the old name of the plug-in in the settings. |
| [`setup/map_updates.h`](setup/map_updates.h) | Warns when the vACC changes the ground maps. |

### Fonts and data

| File | What it is |
|---|---|
| [`data/font_labels.h`](data/font_labels.h) | The font of the labels. |
| [`data/font_windows.h`](data/font_windows.h) | The font of the windows. |
| [`data/font_lists.h`](data/font_lists.h) | The font of the lists. |
| [`data/font_areas.h`](data/font_areas.h) | The font of the numbers of the areas. |
| [`data/font_areas_zoom.h`](data/font_areas_zoom.h) | The same font in several sizes. |
| [`data/elevations.h`](data/elevations.h) | The elevation of the airports. |
| [`data/app_map.h`](data/app_map.h) | The coastline and the CTR of the APP window. |
