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

local function weather()
    local value
    local unit
    value = string.format("%3d", math.round(WEATHER.Temperature))
    unit = '°' .. WEATHER.TemperatureUnit

    return {
        widgets = {
            Widget.Image {
                image = WEATHER[WEATHER.ImageKey],
                position = { x = 0, y = 0 },
                size = { width = SCREEN.Height, height = SCREEN.Height },
            },
            Widget.Text {
                text = value,
                font_size = 30,
                text_offset = 1,
                position = { x = SCREEN.Height, y = 0 },
                size = { width = SCREEN.Height * 2, height = SCREEN.Height * 2 / 3 },
            },
            Widget.Text {
                text = unit,
                position = { x = 96, y = 0 },
                size = { width = 30, height = 13 },
            },
            Widget.Text {
                text = string.format("%.3s %02d:%02d", CLOCK.DayNames[CLOCK.WeekDay], CLOCK.Hours, CLOCK.Minutes),
                position = { x = SCREEN.Height + 4, y = SCREEN.Height / 2 + 4 },
                size = { width = SCREEN.Height * 2, height = SCREEN.Height / 2 - 4 },
            },
        },
        duration = Duration.from_secs(1),
    }
end

SCREEN_BUILDER
    :new('SteelSeries Apex 7')
    :with_layout_group({
        {
            layout = oled1090,
            run_on = { 'OLED1090.altitude' },
        },
    })
    :register()
