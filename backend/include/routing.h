#pragma once

#ifndef BUSFINDER_BACKEND_ROUTING_H
#define BUSFINDER_BACKEND_ROUTING_H

#include "route_data.h"
#include "stopfinder.h"
#include "translator.h"
#include "transporttable.h"
#include <filesystem>
#include <unordered_map>
#include <vector>

struct RoutingOptions {
  const int search_window{30};
  const double time_for_change{0.5};
  const double walking_multiplier{1.01};
  const double walking_pace{60};
  const int adjacent_stops{40};
};

class Routing {
public:
  // Searching parameters
  const int search_window;
  const double time_for_change;
  const double walking_multiplier;
  const double walking_pace;
  const int adjacent_stops;

  struct Node {
    std::string stop_name;
    std::string line_id;

    /**
     * Default three-way operator; will compare the nodes by the text fields in the order they are declared.
     * @param n1 node 1
     * @param n2 node 2
     * @return < 0 if the n1 comes first, > 0 if n2 comes first and 0 if nodes are equal.
     */
    friend auto operator<=>(const Node &n1, const Node &n2) = default;
  };

  struct NodeTimeInfo {
    float cost_from_start;
    std::chrono::zoned_time<std::chrono::seconds>
    real_time;
  };

  struct NodeTransport {
    std::string line_id;
    std::chrono::zoned_time<std::chrono::seconds> departure;
    std::chrono::zoned_time<std::chrono::seconds> arrival;
  };

  /**
   * For API usage
   */
  explicit Routing(std::chrono::zoned_time<std::chrono::seconds> time_arg,
                   const std::filesystem::path &walking_csv_path,
                   const RoutingOptions &options);

  RouteData find_route(const std::string &start, const std::string &target,
                       std::chrono::zoned_time<std::chrono::seconds> time, size_t* out_nodes_visited=nullptr);

private:
  std::filesystem::path csv_path_;
  std::unordered_map<std::pair<std::string, std::string>, double, PairHash>
  walking_times_;
  TransportTable ttable_;
  StopFinder sf_;
  Translator translator_;

  void load_walking_csv();

  template <typename Callback>
  int transport_between_stops(
    const Node& old_node, const std::string &stop_id2,
    const std::chrono::zoned_time<std::chrono::seconds>& time, const std::pair<NodeTimeInfo, NodeTransport>& record_for_old_node, Callback&& relax_edge) {
    auto local_timepoint = time.get_local_time();
    int result=0;
    auto midnight = std::chrono::floor<std::chrono::days>(local_timepoint);
    auto houradmin = std::chrono::duration_cast<std::chrono::minutes>(local_timepoint - midnight).count();


    auto it = ttable_.table_.find({old_node.stop_name, stop_id2});
    if (it == ttable_.table_.end()) {
      return result;
    }

    const auto &possible_trips = it->second;

    for (const auto &option: possible_trips) {
      if (option.time_stop1 >= houradmin) {
        auto t1 = midnight + std::chrono::minutes(option.time_stop1);
        auto t2 = midnight + std::chrono::minutes(option.time_stop2);
        if (t1 > local_timepoint + static_cast<std::chrono::minutes>(search_window)) break;

        NodeTransport nt{
          option.trip_id,
          std::chrono::zoned_time{time.get_time_zone(), t1},
          std::chrono::zoned_time{time.get_time_zone(), t2}
        };
        auto delta =nt.arrival.get_local_time() - record_for_old_node.first.real_time.get_local_time();
        auto total_seconds = std::chrono::duration_cast<std::chrono::seconds>(delta).count();
        auto time_to_arrive = total_seconds / 60.0f;
        auto add_cost = time_to_arrive;
        bool is_old_node_not_walk =
              (old_node.line_id != "walk" &&
               old_node.line_id != "walk - safety net");

        if (is_old_node_not_walk && old_node.line_id != nt.line_id)
          add_cost += this->time_for_change;

        relax_edge(stop_id2, nt, add_cost);
        result++;
      }
    }
    return result;
  }

  template <typename Callback>
  int transport_between_stops_reverse(
  const std::string &stop_id1,  const Node& old_node,
  const std::chrono::zoned_time<std::chrono::seconds>& time, Callback&& relax_edge) {
    auto local_timepoint = time.get_local_time();
    int result=0;
    auto midnight = std::chrono::floor<std::chrono::days>(local_timepoint);
    auto houradmin = std::chrono::duration_cast<std::chrono::minutes>(local_timepoint - midnight).count();

    auto it = ttable_.table_.find({stop_id1, old_node.stop_name});
    if (it == ttable_.table_.end()) {
      return result;
    }

    const auto &possible_trips = it->second;

    for (const auto &option: std::views::reverse(possible_trips)) {
      if (option.time_stop1 < houradmin - search_window) {
        break;
      }
      
      if (option.time_stop2 <= houradmin) {
        auto t1 = midnight + std::chrono::minutes(option.time_stop1);
        auto t2 = midnight + std::chrono::minutes(option.time_stop2);

        NodeTransport nt{
          option.trip_id,
          std::chrono::zoned_time{time.get_time_zone(), t1},
          std::chrono::zoned_time{time.get_time_zone(), t2}
        };
        //here
        result++;
        auto delta = time.get_local_time() -
                         nt.departure.get_local_time();
        auto total_seconds =
            std::chrono::duration_cast<std::chrono::seconds>(delta).count();
        auto time_to_arrive = total_seconds / 60.0f;
        auto add_cost = time_to_arrive;

        bool is_old_node_not_walk =
        (old_node.line_id != "walk" &&
         old_node.line_id != "walk - safety net");

        if (is_old_node_not_walk && old_node.line_id != nt.line_id)
          add_cost += this->time_for_change;

        relax_edge(stop_id1, nt, add_cost);
      }
    }
    return result;
  }

  std::optional<NodeTransport>
  walking_between_stops(const std::string &stop_id1,
                        const std::string &stop_id2,
                        std::chrono::zoned_time<std::chrono::seconds> time);

  std::optional<NodeTransport> walking_between_stops_reverse(
    const std::string &stop_id1, const std::string &stop_id2,
    std::chrono::zoned_time<std::chrono::seconds> time);

  std::vector<std::pair<Node, std::pair<NodeTimeInfo, NodeTransport> > >
  dijkstra_farsighted(const std::string &start, const std::string &target,
                      std::chrono::zoned_time<std::chrono::seconds> time, size_t* out_nodes_visited = nullptr);

  std::vector<std::pair<Node, std::pair<NodeTimeInfo, NodeTransport> > >
  dijkstra_reversed(const std::string &start, const std::string &target,
                    std::chrono::zoned_time<std::chrono::seconds> time, size_t* out_nodes_visited = nullptr);

public:
  /**
   * For testing; doesn't set searching parameters
   */
  explicit Routing(std::filesystem::path walking_csv_path, TransportTable ttable, const StopFinder &sfinder,
                   Translator &translator, const RoutingOptions &options);
};

#endif // BUSFINDER_BACKEND_ROUTING_H
