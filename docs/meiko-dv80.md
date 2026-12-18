# MEIKO DV 80 — machine and sources

[← Back to overview](index.md)

The dishwasher that the timer replaces. This page collects what is known about
its cam timer and every source found so far, and says which source was read
and which only appeared in a search result.

## Scope of the timer

Decided by the project owner:

- The timer controls **three relays**: cleaning agent (Reiniger), wash cycle
  (Waschgang) and rinse aid (Klarspüler).
- Filling and heating are **not** controlled by the ESP. They stay manual on
  the machine.
- The configuration keeps **8 channels**. Three are used (cleaning agent, wash
  cycle, rinse aid); five are disabled but available for later use.
- The default cycle is **85.5 s**, the length of the current machine. The
  service section of the web page can change it, for a different machine. The
  change is only possible while the timer is idle.

Open for the design: the timing of the cleaning agent and rinse aid relays
within the cycle. See [Hardware](hardware.md) for the pin plan.

## What was found

**Read:** the German operating manual of the DV 80.2 (2002, update 2014). It
describes an electronic control with program keys, not a cam timer.

| Item | Value in the manual |
|---|---|
| Wash programs, total duration | 60, 90, 120, 180, 210, 240, 270, 300 and 360 s |
| Wash phase within a program | 41 to 341 s |
| Boiler temperature | 65, 80, 83 or 85 °C |
| Rinse time (parameter 204) | 4 to 30 s, factory value 6 s |
| Fan after the wash | about 3 minutes |

The manual does not contain an 85.5 s cycle, a cam timer or channel numbers.
It covers the DV 80.2, which may differ from the DV 80 in the project.

**Search results only (not read):**

| Source | Type | Note |
|---|---|---|
| [MEIKO DV80.2 English manual (partstown)](https://www.partstown.com/modelManual/MEI-DV80-2_iom.pdf) | operating manual, US | Search snippet gives 59 s as the standard cycle |
| [MEIKO DV80.2 US owner's manual](https://www.meiko.com/fileadmin/editor_upload/meiko.us/Downloads/Door_types/DV_80.2/Manual_DV_80-2.pdf) | operating manual, US | States that a wiring diagram is inside the lower front compartment |
| [MEIKO DV80.2 manual (partstown, 2022)](https://www.partstown.com/modelManual/MEI-DV80-2-DV80-2WAHR_iom.pdf?v=1690567666031) | operating manual, US | Same model, newer edition |
| [MEIKO DV80.2 manual (partnernet, 2026)](https://partnernet.meiko-global.com/download/5106/en) | operating manual, English | MEIKO partner portal |
| [MEIKO DV80.2 (partnernet)](https://partnernet.meiko-global.com/download/5108/en) | English document | MEIKO partner portal |
| [MEIKO DV80.2 German manual (partnernet)](https://partnernet.meiko-global.com/download/6297/de) | German manual | MEIKO partner portal |
| [DV 80.2 manual (manualslib, edition 1)](https://www.manualslib.com/manual/3573671/Meiko-Dv-80-2.html) | operating instructions | Third-party copy |
| [DV 80.2 manual (manualslib, edition 2)](https://www.manualslib.com/manual/1204240/Meiko-Dv-80-2.html) | operating instructions | Third-party copy |
| [DV 80.2 owner's manual (manualslib, table of contents)](https://www.manualslib.com/manual/727716/Meiko-Dv-80-2.html?page=2) | owner's manual | Third-party copy |
| [DV 80.2 general manual (manualmachine.com)](https://manualmachine.com/meiko/dv802/16333756-general-manual/) | general manual | Third-party copy |
| [DV 80.2 general manual (manualzz.com)](https://manualzz.com/doc/20382444/meiko-dv80.2-general-manual) | general manual | Third-party copy |
| [DV 80.2 / DV 200.2 operating manual (readkong)](https://de.readkong.com/page/dv-80-2-dv-200-2-betriebsanleitung-geschirrspulmaschine-8496176) | German operating manual | Third-party copy |
| [DV 80.2 product page (ckitchen)](https://www.ckitchen.com/p/meiko-dv-80-2-point-2-series-dishwasher.html) | product page | Mentions the DV 80.2 Point 2 series |
| [MEIKO door-type dishwashers, DV series](https://www.meiko.com/en-us/products/commercial-dishwashers/door-type-dishwashers/dv-series) | product page | Overview of the series |
| [MEIKO technical documentation](https://www.meiko.com/en-us/service/technical-documentation) | documentation portal | Wiring diagrams per supply voltage (208–230 V 1-phase, 208–230 V 3-phase, 460 V 3-phase) for the DV 80.2 |
| [Meiko device database (device.report)](https://device.report/meiko) | device database | Lists diagrams for DV 80 and DV 80 T at 208–240 V 1-phase |
| [Wiring diagram mirror (device.report)](https://device.report/m/7536649501fddb23e8c341628f09b1caed56a9526e3011c7738466afb945814e.pdf) | PDF, mirror of the DV 80.2 German manual | Same document as the German manual above |
| [DV80.2 spare parts manual, 60 Hz (platonservice)](https://platonservice.com/wa-data/public/site/detalirovki/Meiko/DV80.2_60Hz_%D0%92%D0%BE%D0%B4%D1%8F%D0%BD%D0%BE%D0%B9%20%D0%B7%D0%BD%D0%B0%D0%BA.pdf) | spare parts manual | Third-party copy, Russian site, 60 Hz model |

Not relevant to the machine: the [Wikipedia article on the LC80](https://en.wikipedia.org/wiki/LC80)
came up in a search but describes a different device.

## Open

- The machine's model, voltage and serial number are not confirmed. The
  nameplate would settle which documentation applies.
- No source describes a cam timer with an 85.5 s cycle and 4 channels.
- The wiring diagrams found so far are for the electronic DV 80.2 and show
  the control, not necessarily the cam switch positions.

**Next steps:** read the nameplate, photograph the cam unit (cams and switch
positions), and check the wiring diagram inside the machine.

## Related pages

- [Hardware](hardware.md) — boards and pins of the timer
- [Mission and status](project.md) — what this project is for
