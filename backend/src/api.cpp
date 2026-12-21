#include <api.h>
#include <chrono>
#include <crow.h>
#include <route_data.h>
#include <routing.h>
#include <translator.h>

#include "config.h"

api::api() {
  CROW_ROUTE(app_, "/route/route_stops")
  ([](const crow::request &req) {
    const auto start = std::chrono::system_clock::now();
    char *stopid1 = req.url_params.get("stopid1");
    char *stopid2 = req.url_params.get("stopid2");
    char *datetime = req.url_params.get("datetime");

    if (!stopid1)
      return crow::response(400, "Missing 'stopid1' parameter");
    if (!stopid2)
      return crow::response(400, "Missing 'stopid2' parameter");
    if (!datetime)
      return crow::response(400, "Missing 'datetime' parameter");

    auto parsed_time = parse_time(datetime);
    Routing r = make_routing(parsed_time, req);
    const RouteData route = r.find_route(stopid1, stopid2, parsed_time);
    const auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::system_clock::now() - start);
    std::cout << "search duration: " << duration.count() / 1000 << "s "
        << duration.count() % 1000 << "ms" << std::endl;
    return crow::response(make_default_response(route));
  });

  CROW_ROUTE(app_, "/route/route_coords")
  ([](const crow::request &req) {
    //TODO finish this for coordinate-based routing (WIP)
    char *coords1_lat = req.url_params.get("coords1_lat");
    char *coords1_lon = req.url_params.get("coords1_lon");
    char *coords2_lat = req.url_params.get("coords2_lat");
    char *coords2_lon = req.url_params.get("coords2_lon");
    char *datetime = req.url_params.get("datetime");

    if (!coords1_lat)
      return crow::response(400, "Missing 'coords1_lat' parameter");
    if (!coords1_lon)
      return crow::response(400, "Missing 'coords1_lon' parameter");
    if (!coords2_lat)
      return crow::response(400, "Missing 'coords2_lat' parameter");
    if (!coords2_lon)
      return crow::response(400, "Missing 'coords2_lon' parameter");
    if (!datetime)
      return crow::response(400, "Missing 'time' parameter");

    // auto parsed_time = parse_time(datetime);
    // Routing r(parsed_time);
    // const route_data route = r.output(stopid1, stopid2, parsed_time);
    return crow::response();
  });

  CROW_ROUTE(app_, "/stops")
      ([]() { return crow::response(make_stop_list()); });
}

Routing
api::make_routing(std::chrono::zoned_time<std::chrono::seconds> parsed_time,
                  const crow::request &req) {
  const int search_window =
      std::stoi(req.url_params.get("search_window") != nullptr
                  ? req.url_params.get("search_window")
                  : "30");
  const double time_for_change =
      std::stod(req.url_params.get("time_for_change") != nullptr
                  ? req.url_params.get("time_for_change")
                  : "0.5");
  const double walking_multiplier =
      std::stod(req.url_params.get("walking_multiplier") != nullptr
                  ? req.url_params.get("walking_multiplier")
                  : "1.01");
  const int adjacent_stops =
      std::stoi(req.url_params.get("adjacent_stops") != nullptr
                  ? req.url_params.get("adjacent_stops")
                  : "40");
  const RoutingOptions options{
    search_window, time_for_change,
    walking_multiplier, 60, adjacent_stops
  };
  return Routing(parsed_time, Config::walking_csv_path, options);
}

crow::json::wvalue api::make_default_response(const RouteData &data) {
  crow::json::wvalue result;
  result["start_stop"] = data.start_stop;
  result["end_stop"] = data.end_stop;
  result["start_time"] = data.start_time;
  result["end_time"] = data.end_time;
  std::vector<crow::json::wvalue> route_proper;
  route_proper.reserve(data.route_proper.size());

  for (const auto &node: data.route_proper) {
    crow::json::wvalue route_proper_node;
    route_proper_node["stop_id"] = node.stop_id;
    route_proper_node["stop_coords"] =
        std::vector{node.stop_coords.first, node.stop_coords.second};
    route_proper_node["stop_name"] = node.stop_name;
    route_proper_node["type"] = node.type;
    route_proper_node["route_name"] = node.route_name;
    route_proper_node["time"] = node.time;

    route_proper.push_back(std::move(route_proper_node));
  }
  result["route_proper"] = std::move(route_proper);
  return result;
}

std::chrono::zoned_time<std::chrono::seconds>
api::parse_time(const std::string &time_str) {
  std::istringstream ss{time_str};
  std::chrono::local_time<std::chrono::seconds> parsed_local;

  ss >> std::chrono::parse("%Y-%m-%d %H:%M:%S", parsed_local);
  if (ss.fail())
    throw std::invalid_argument("The time string is ill-formed.");
  return std::chrono::zoned_time{"Europe/Warsaw", parsed_local};
}

crow::json::wvalue api::make_stop_list() {
  Translator stop_list_generator{};
  crow::json::wvalue result;
  std::vector<crow::json::wvalue> stop_list;
  stop_list.reserve(stop_list_generator.stop_name.size());
  for (const auto &[id, name]: stop_list_generator.stop_name) {
    crow::json::wvalue entry;
    entry["id"] = id;
    entry["name"] = name;
    stop_list.push_back(entry);
  }
  result["stoplist"] = std::move(stop_list);
  return result;
}

void api::run() { app_.port(18080).multithreaded().run(); }
