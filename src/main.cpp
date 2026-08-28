#include <iostream>
#include <memory>
#include <string>
#include <chrono>
#include <thread>

#include <cpr/cpr.h>
#include "nlohmann/json.hpp"
#include <grpcpp/grpcpp.h>
#include "plugin.grpc.pb.h"

#include "aircraft.h"

using json = nlohmann::json;

const double HOME_LAT      = ***REMOVED***;
const double HOME_LON      = ***REMOVED***;
const std::string HOME_AD  = "***REMOVED***";
const int TA_FT            = 4500;

const int CHECK_INTERVAL  = 15;
const double DEFAULT_MAX_DISTANCE = 10; // km

const int QNH_CHECK_INTERVAL = 3600;

void set_display(plugin::EventData *event, Aircraft ac, int qnh = 1013, bool show_speed = false) {
    plugin::Field cs_field;
    plugin::Field type_field;
    plugin::Field alt_field; 
    plugin::Field dis_field;

    std::string alt_string;
    if (show_speed) {
        alt_string = std::to_string(static_cast<int>(std::round(ac.gs)));
        alt_string += " kt";
    } else {
        if (ac.baro_alt_ft < TA_FT) {
            alt_string = std::to_string(static_cast<int>(ac.baro_alt_ft - (1013 - qnh)*30));
            alt_string += " ft";
        } else {
            alt_string = "FL";
            if (ac.baro_alt_ft < 10000) {
                alt_string += "0";
            }
            alt_string += std::to_string(static_cast<int>(ac.baro_alt_ft / 100));
        }
    }

    cs_field.set_f_string(ac.callsign);
    type_field.set_f_string(ac.icao_type);
    alt_field.set_f_string(alt_string);
    dis_field.set_f_float(ac.distance);
    (*event->mutable_fields()->mutable_items())["callsign"] = cs_field;
    (*event->mutable_fields()->mutable_items())["icao_type"] = type_field;
    (*event->mutable_fields()->mutable_items())["altitude"] = alt_field;
    (*event->mutable_fields()->mutable_items())["distance"] = dis_field;
}

int main(int argc, char** argv) {
    if (argc <= 1) {
        std::cerr << "A server address of OmniLED (e.g. localhost:45000) is required." << std::endl;
        return 1;
    }
    std::string host;
    host = argv[1];
    auto channel = grpc::CreateChannel(
        host,
        grpc::InsecureChannelCredentials()
    );

    double max_distance = DEFAULT_MAX_DISTANCE;
    if (argc > 2) {
        max_distance = std::atoi(argv[2]);
    }

    std::unique_ptr<plugin::Plugin::Stub> stub =
        plugin::Plugin::NewStub(channel);

    plugin::EventData event;
    event.set_name("OLED1090");
   
    int qnh = 1013;
    std::time_t last_qnh_update = 0;

    auto timeout = std::chrono::seconds(0);
    std::time_t now;
    std::time_t last_adsb_check = 0;
    bool is_tracking = false;
    bool show_speed = false;

    while (true) {
        std::this_thread::sleep_for(timeout);

        now = std::time(0);
        
        Aircraft ac;

        if (now - last_adsb_check >= CHECK_INTERVAL || (now - last_adsb_check >= 1 && is_tracking)) {
            std::thread t(get_aircraft, &ac, max_distance, HOME_LAT, HOME_LON);
            while (ac.status == UNKNOWN) {}
            t.join();
            show_speed = !show_speed;
    
            last_adsb_check = now;
        }

        if (now - last_qnh_update >= QNH_CHECK_INTERVAL) {
            cpr::Response metar = cpr::Get(cpr::Url("https://aviationweather.gov/api/data/metar?ids=" + HOME_AD + "&format=json"), cpr::Timeout(5000));
            if (metar.elapsed > 5) {
                std::cerr << "Can't update QNH: aviationweather.gov unreachable." << std::endl;
            } else {
                try {
                    json metar_result;
                    
                    metar_result = json::parse(metar.text);
                    qnh = metar_result[0]["altim"];
                    last_qnh_update = now;
    
                    std::cout << "QNH updated: " << qnh << std::endl;
                } catch (...) {
                    std::cerr << "Can't update QNH: exception occured." << std::endl;
                }
            }
        }
        
        plugin::Field clear_field;
        if (ac.status == SUCCESS) {
            clear_field.set_f_bool(false);
            timeout = std::chrono::seconds(1);
            is_tracking = true;
        } else {
            clear_field.set_f_bool(true);
            timeout = std::chrono::seconds(CHECK_INTERVAL - 1);
            is_tracking = false;
           
            // all fields have to be set for OmniLED to handle
            // it correctly. 
            ac.callsign = "";
            ac.icao_type = "";
            ac.baro_alt_ft = 1;
            ac.distance = 0;
        }

        set_display(&event, ac, qnh, show_speed);
        (*event.mutable_fields()->mutable_items())["clear"] = clear_field;

        plugin::EventResponse response;
        grpc::ClientContext context;

        grpc::Status status = stub->Event(&context, event, &response);

        if (!status.ok()) {
            std::cerr << "RPC failed: "
                      << status.error_message() << std::endl;
            return 1;
        }
    }

    return 0;
}
