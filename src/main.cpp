#include <cpr/cpr.h>
#include <grpcpp/grpcpp.h>

#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

#include "args.hxx"
#include "backend.h"
#include "backends/adsbfi.h"
#include "backends/readsb-api.h"
#include "backends/readsb-file.h"
#include "nlohmann/json.hpp"
#include "plugin.grpc.pb.h"

using json = nlohmann::json;

void set_display(plugin::EventData *event, Aircraft ac, int qnh = 1013,
                 bool show_speed = false, double trans_alt = 5000) {
  plugin::Field cs_field;
  plugin::Field type_field;
  plugin::Field alt_field;
  plugin::Field dis_field;

  std::string alt_string;
  if (show_speed) {
    alt_string = std::to_string(static_cast<int>(std::round(ac.gs)));
    alt_string += " kt";
  } else {
    if (ac.baro_alt_ft < trans_alt) {
      alt_string =
          std::to_string(static_cast<int>(ac.baro_alt_ft - (1013 - qnh) * 30));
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

int main(int argc, char **argv) {
  args::ArgumentParser parser(
      "Show nearby aircraft on your SteelSeries OLED display.");
  args::HelpFlag help(parser, "help", "Display this help message.",
                      {'h', "help"});
  args::ValueFlag<std::string> host_a(parser, "host",
                                      "Where OmniLED is listening.", {"host"}, args::Options::Required);
  args::ValueFlag<std::string> backend_a(
      parser, "backend", "The backend to use to fetch aircraft.",
      {"backend"}, "adsbfi");
  args::Group readsb(parser, "Readsb (API & file)");
  args::ValueFlag<std::string> readsb_file_path(
      readsb, "readsb-file-path", "The path to the `aircraft.json` file.",
      {"readsb-file-path"});
  args::ValueFlag<std::string> readsb_api_host(
      readsb, "readsb-api-host",
      "Where the API is listening (e.g. `localhost:8042`).",
      {"readsb-api-host"}, "/run/readsb/aircraft.json");
  args::ValueFlag<double> max_distance_a(
      parser, "max-distance",
      "Maximum distance of aircraft in kilometres for it to be considered "
      "\"close\".",
      {"max-distance", "maximum-distance"}, 15);
  args::ValueFlag<double> adsb_check_interval_a(
      parser, "adsb-check-interval",
      "How long to wait in seconds before checking the backend again.",
      {"adsb-check-int", "adsb-check-interval"}, 15);
  args::ValueFlag<double> qnh_check_interval_a(
      parser, "qnh-check-interval",
      "How long to wait in seconds before refreshing the "
      "[QNH](https://en.wikipedia.org/wiki/QNH)-value.",
      {"qnh-check-int", "qnh-check-interval"}, 7200);
  args::ValueFlag<double> lat_a(
      parser, "latitude",
      "The latitude part of your location, decimal degrees.",
      {"lat", "latitude"}, 49.0097);
  args::ValueFlag<double> lon_a(
      parser, "longitude",
      "The longitude part of your location, decimal degrees.",
      {"lon", "longitude"}, 2.5478);
  args::ValueFlag<std::string> aerodrome(
      parser, "aerodrome",
      "The 4-letter ICAO code of the airport closest to you (must have a METAR "
      "station on "
      "[aviationweather.gov](https://aviationweather.gov/data/metar/)).",
      {"ad", "aerodrome"}, "LFPG");
  args::ValueFlag<int> transition_alt_a(
      parser, "transition-altitude",
      "The [transition "
      "altitude](https://en.wikipedia.org/wiki/"
      "Flight_level#Transition_altitude) at your location in feet.",
      {"trans-alt", "trans-altitude", "transition-altitude"}, 5000);
  args::ValueFlag<std::string> ac_types_path_a(
      parser, "ac-types-path",
      "The path to the `aircraft-types.json` file, see README.md",
      {"ac-types-path", "aircraft-types-path"});

  try {
    parser.ParseCLI(argc, argv);
  } catch (args::Help) {
    std::cout << parser;
    return 0;
  } catch (args::ParseError e) {
    std::cerr << e.what() << std::endl;
    std::cerr << parser;
    return 1;
  } catch (args::ValidationError e) {
    std::cerr << e.what() << std::endl;
    std::cerr << parser;
    return 1;
  }

  std::string host;
  if (host_a) {
    host = args::get(host_a);
  } else {
    std::cerr << "ERROR: --host=HOST is required." << std::endl;
    return 1;
  }

  auto channel = grpc::CreateChannel(host, grpc::InsecureChannelCredentials());

  std::string backend_name = "adsbfi";
  if (backend_a)
    backend_name = args::get(backend_a);

  std::unique_ptr<Backend> backend;
  if (backend_name == "readsb-file") {
    backend = std::make_unique<ReadsbFileBackend>();
    backend->input = args::get(readsb_file_path);
    std::cout << "Using readsb-file (" << backend->input << ") as the backend."
              << std::endl;
  } else if (backend_name == "readsb-api") {
    backend = std::make_unique<ReadsbApiBackend>();
    if (readsb_api_host) {
      backend->input = args::get(readsb_api_host);
    } else {
      std::cerr << "ERROR: no host provided for the readsb API. A host is for "
                   "example 'localhost:8042' if readsb is hosted on this "
                   "computer and '--net-api-port 8042' was passed to readsb."
                << std::endl;
      return 1;
    }
    std::cout << "Using readsb-api (" << backend->input << ") as the backend."
              << std::endl;
  } else if (backend_name == "adsbfi") {
    backend = std::make_unique<AdsbfiBackend>();
    backend->should_limit = true;
    backend->provides_types = true;

    std::cout << "Using https://adsb.fi/ as the backend." << std::endl;
  } else {
    std::cerr << "ERROR: unknown backend '" << backend_name << "'."
              << std::endl;
    return 1;
  }

  double max_distance = args::get(max_distance_a);
  double adsb_check_interval = args::get(adsb_check_interval_a);
  double qnh_check_interval = args::get(qnh_check_interval_a);
  if (max_distance < 1 || max_distance > 50) {
    std::cerr << "ERROR: maximum distance provided is out of range: 1 - 50"
              << std::endl;
    return 1;
  }
  if (backend->should_limit && adsb_check_interval < 10) {
    std::cerr << "ERROR: ADS-B check interval is too low (< 10s) for a limited "
                 "backend"
              << std::endl;
    return 1;
  } else if (adsb_check_interval < 5) {
    std::cout << "WARNING: ADS-B check interval is lower than 5 seconds. Are "
                 "you sure that isn't too fast?"
              << std::endl;
  }
  if (qnh_check_interval < 1800) {
    std::cerr << "ERROR: QNH check interval is lower than 30 minutes."
              << std::endl;
    return 1;
  }

  double lat = args::get(lat_a);
  double lon = args::get(lon_a);
  std::string ad = args::get(aerodrome);
  int transition_alt = args::get(transition_alt_a);

  if (lat < -90 || lat > 90) {
    std::cerr << "ERROR: invalid latitude" << std::endl;
    return 1;
  }
  if (lon < -180 || lon > 180) {
    std::cerr << "ERROR: invalid longitude" << std::endl;
    return 1;
  }
  if (ad.length() != 4) {
    std::cerr << "ERROR: invalid aerodrome, should be a 4-letter ICAO code."
              << std::endl;
    return 1;
  }
  if (transition_alt < 0) {
    std::cerr << "ERROR: invalid transition altitude, should be positive."
              << std::endl;
    return 1;
  }

  backend->ref_lat = lat;
  backend->ref_lon = lon;
  backend->threshold_km = max_distance;

  std::string ac_types_path;
  if (ac_types_path_a) {
    ac_types_path = args::get(ac_types_path_a);
  }
  else if (!backend->provides_types) {
    std::cout
        << "WARNING: no --ac-types-path passed, will not show aircraft types."
        << std::endl;
  }

  std::unique_ptr<plugin::Plugin::Stub> stub = plugin::Plugin::NewStub(channel);

  plugin::EventData event;
  event.set_name("OLED1090");

  int qnh = 1013;
  std::time_t last_qnh_update = 0;

  auto timeout = std::chrono::seconds(0);
  std::time_t now;
  std::time_t last_adsb_check = 0;
  bool is_tracking = false;
  bool show_speed = false;
  Aircraft previous_aircraft;

  while (true) {
    std::this_thread::sleep_for(timeout);

    now = std::time(0);

    Aircraft ac;

    if (now - last_adsb_check >= adsb_check_interval ||
        (now - last_adsb_check >= 1 && is_tracking)) {
      std::thread t(get_aircraft, &ac, &previous_aircraft, backend.get(),
                    ac_types_path);
      while (ac.status == UNKNOWN) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
      }
      t.join();
      show_speed = !show_speed;

      last_adsb_check = now;
    }

    if (now - last_qnh_update >= qnh_check_interval) {
      cpr::Response metar = cpr::Get(
          cpr::Url("https://aviationweather.gov/api/data/metar?ids=" + ad +
                   "&format=json"),
          cpr::Timeout(5000));
      if (metar.elapsed > 5) {
        std::cerr << "ERROR: can't update QNH, aviationweather.gov is "
                     "unreachable (timeout of 5s exceeded)."
                  << std::endl;
      } else {
        try {
          json metar_result;

          metar_result = json::parse(metar.text);
          qnh = metar_result[0]["altim"];
          last_qnh_update = now;

          std::cout << "QNH updated: " << qnh << std::endl;
        } catch (const std::exception &ex) {
          std::cerr << "ERROR: can't update QNH, exception occured: "
                    << ex.what() << std::endl;
        }
      }
    }

    plugin::Field clear_field;
    if (ac.status == SUCCESS) {
      clear_field.set_f_bool(false);
      if (backend->should_limit) {
        timeout = std::chrono::seconds(3);
      } else {
        timeout = std::chrono::seconds(1);
      }
      is_tracking = true;
    } else {
      clear_field.set_f_bool(true);
      if (ac.status == BACKEND_DOWN) {
        timeout = std::chrono::seconds(60);
      } else {
        timeout =
            std::chrono::seconds(static_cast<int>(adsb_check_interval) - 1);
      }
      is_tracking = false;

      // all fields have to be set for OmniLED to handle
      // it correctly.
      ac.callsign = "";
      ac.icao_type = "";
      ac.baro_alt_ft = 1;
      ac.distance = 0;
    }

    set_display(&event, ac, qnh, show_speed, transition_alt);
    (*event.mutable_fields()->mutable_items())["clear"] = clear_field;

    plugin::EventResponse response;
    grpc::ClientContext context;

    grpc::Status status = stub->Event(&context, event, &response);

    if (!status.ok()) {
      std::cerr << "ERROR: RPC failed: " << status.error_message() << std::endl;
      return 1;
    }
  }

  return 0;
}
