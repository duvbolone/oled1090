# oled1090
## Usage
This program is intended to be used through [OmniLED](https://github.com/llMBQll/OmniLED/).

## Aircraft database
The database is sourced from ADS-B Exchange. It can be downloaded [here](https://downloads.adsbexchange.com/downloads/basic-ac-db.json.gz). [`create_database.py`](create_database.py) can be used to create the required `aircraft_types.json`.

## OmniLED recommended configuration
### `applications.lua`
The second number is the maximum distance.
```lua
load_app {
    path = get_default_path('oled1090'),
    args = { SERVER.Address, 10 },
}
```

### `devices.lua`
Place the following somewhere in the file (e.g. after the Apex 7 TKL entry) before the `emulator` block. Only if you're using an Apex 7 of course.

```lua
hid_device {
    name = 'SteelSeries Apex 7',
    screen_size = {
        width = 128,
        height = 40,
    },
    hid_settings = {
        vendor_id = '0x1038',
        product_id = '0x1612',
        interface = '0x01',
    },
    transform = transform_data({ prepend = {0x61}, append = {0x00} }),
    memory_layout = MemoryLayout.SteelSeries,
}
```

### `scripts.lua`
```lua
local function oled1090()
    local function calc_w(l, fs)
        return math.floor(l * (fs*0.53))
    end
    
    local cs = OLED1090.callsign
    local icao_type = OLED1090.icao_type
    local dis = OLED1090.distance
    local alt = OLED1090.altitude

    if OLED1090.clear then
        cs = ""
        icao_type = ""
        dis = 0
        alt = ""
    end


    local font_size = 20
    local padding = 3

    local cs_w = calc_w(#cs, font_size)

    local t_f = 0.6
    local t_w = calc_w(#icao_type, t_f*font_size)

    local alt_fs_f = 0.75
    local alt_w = calc_w(#alt, alt_fs_f*font_size)

    local dis_fs_f = 0.6
    local dis_string = string.format('%.1f', dis) .. " km"

    local dis_w = calc_w(#dis_string, dis_fs_f*font_size)

    if cs == "" then
        icao_type = ""
        dis_string = ""
        alt = ""
    end

    return {
        widgets = {
            Widget.Text {
                text = cs,
                font_size = FontSize.Value(font_size),
                position = { x = padding, y = padding },
                size = { width = cs_w, height = font_size }
            },
            Widget.Text {
                text = icao_type,
                font_size = FontSize.Value(font_size*t_f),
                position = { x = 2*padding + cs_w, y = padding },
                size = { width = t_w + padding, height = font_size*t_f }
            },
            Widget.Text {
                text = alt,
                font_size = FontSize.Value(font_size*alt_fs_f),
                position = { x = padding, y = padding + font_size },
                size = { width = SCREEN.Width * 3/5, height = font_size * alt_fs_f }
            },
            Widget.Text {
                text = dis_string,
                font_size = FontSize.Value(font_size*dis_fs_f),
                position = { x = SCREEN.Width - dis_w*1.1 - padding, y = padding + font_size },
                size = { width = SCREEN.Width * 2/5, height = font_size * dis_fs_f }
            }
        },
        duration = 1000
    }
end

SCREEN_BUILDER
    :new('SteelSeries Apex 7')
    :with_layout_group({
        {
            layout = oled1090,
            run_on = { 'OLED1090.altitude' },
        }
    })
    :register()
```
