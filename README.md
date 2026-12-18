# oled1090
Shows the aircraft closest to you on your SteelSeries OLED screen through [OmniLED](https://github.com/llMBQll/OmniLED/).

## Usage
The following command line arguments can be passed to the program, for example in [`applications.lua`](omniled/applications.lua). **All arguments are in the form of `--key=value`.**

| Name     | Description             | Default |
| -------- | ----------------------- | ------- |
| `--host` | Where OmniLED is hosted. | None    |
| `--max-distance` | Maximum distance of aircraft in kilometres for it to be considered "close". | `15` |
| `--adsb-check-int` | How long to wait in seconds before checking the backend again. | `15` |
| `--qnh-check-int` | How long to wait in seconds before refreshing the [QNH](https://en.wikipedia.org/wiki/QNH)-value. | `7200` (2 hours) |
| `--lat` | The latitude part of your location, decimaal degrees. | `49.0097` |
| `--lon` | The longitude part of your location, decimal degrees. | `2.5478` |
| `--trans-alt` | The [transition altitude](https://en.wikipedia.org/wiki/Flight_level#Transition_altitude) at your location in feet. | `5000` |
| `--ad` | The 4-letter ICAO code of the airport closest to you (must have a METAR station on [aviationweather.gov](https://aviationweather.gov/data/metar/)). | `LFPG` |
| `--backend` | The backend to use to fetch aircraft. | `readsb` |
| `--ac-types-path` | The path to the `aircraft-types.json` file, see [Aicraft database](#aircraft-database). | None |

### Readsb
| Name     | Description             | Default |
| -------- | ----------------------- | ------- |
| `--readsb-path` | The path to the `aircraft.json` file. | `/run/readsb/aircraft.json` |
## Aircraft database
The database is sourced from ADS-B Exchange. It can be downloaded [here](https://downloads.adsbexchange.com/downloads/basic-ac-db.json.gz). [`create_database.py`](create_database.py) can be used to create the required `aircraft_types.json`.

## OmniLED recommended configuration
See [omniled](omniled) for the files in OmniLED's config directory. Obiviously adapt them to the actual device you have and the command line arguments you want.
