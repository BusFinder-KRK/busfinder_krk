#include <gtest/gtest.h>
#include <chrono>
#include <unordered_map>


#include "routing.h"

namespace {
  using stopPair = std::pair<std::string, std::string>;
  using namespace std::chrono_literals;

  class DijkstraTest : public testing::Test {
  protected:
    std::optional<StopFinder> sf;

    DijkstraTest() {
      std::unordered_map<std::string, std::pair<double, double> > stops{
        {"A", {0.0, 0.0}},
        {"B", {1.0, 1.0}},
        {"C", {2.0, 2.0}},
        {"D", {3.0, 3.0}},
        {"E", {4.0, 4.0}}
      };
      sf.emplace(stops, 5);
    }

    static Translator make_translator() {
      return Translator{
        {{"A", "A", ""}, {"B", "B", ""}, {"C", "C", ""}, {"D", "D", ""}},
        {{"1", "1"}, {"2", "2"}, {"3", "3"}, {"4", "4"}, {"5", "5"}, {"6", "6"}, {"7", "7"}}
      };
    }

  public:
    static std::chrono::zoned_time<std::chrono::seconds> get_time(
      const int hours, const int minutes) {
      const std::chrono::time_zone *tz = std::chrono::current_zone();
      const std::chrono::zoned_time now_local{tz, std::chrono::system_clock::now()};
      const std::chrono::local_days today = std::chrono::floor<std::chrono::days>(now_local.get_local_time());
      const std::chrono::local_time target_local = today + hours * 1h + minutes * 1min;

      const std::chrono::zoned_time target_zoned{tz, target_local};
      return target_zoned;
    }
  };
}

TEST_F(DijkstraTest, AlgorithmPicksShortestDirectRoute) {
  std::unordered_map<stopPair, std::vector<TransportTable::Trip>, PairHash> table{};

  table[{"A", "C"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "11:00", .trip_id = "1"}};
  table[{"A", "B"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "10:30", .trip_id = "2"}};
  table[{"B", "C"}] =
      {{.time_stop1 = "10:40", .time_stop2 = "11:30", .trip_id = "3"}};

  Translator t = make_translator();
  Routing R{
    "tests/fixtures/long_walking_times.csv", TransportTable{table, get_time(11, 0).get_sys_time()}, sf.value(), t,
    RoutingOptions{}
  };
  RouteData result = R.find_route("A", "C", get_time(9, 50));

  ASSERT_EQ("A", result.start_stop);
  ASSERT_EQ("C", result.end_stop);
  ASSERT_EQ("09:50:00", result.start_time);
  ASSERT_EQ("11:00:00", result.end_time);
  ASSERT_EQ(2, result.route_proper.size());

  ASSERT_EQ("A", result.route_proper[0].stop_id);
  ASSERT_EQ("C", result.route_proper[1].stop_id);

  ASSERT_EQ("10:00:00", result.route_proper[0].time);
  ASSERT_EQ("11:00:00", result.route_proper[1].time);
}

TEST_F(DijkstraTest, AlgorithmPicksTwoShortPathsInsteadOfOneLongerPath) {
  std::unordered_map<stopPair, std::vector<TransportTable::Trip>, PairHash> table{};

  table[{"A", "C"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "10:20", .trip_id = "1"}};
  table[{"A", "B"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "11:30", .trip_id = "2"}};
  table[{"C", "B"}] =
      {{.time_stop1 = "10:30", .time_stop2 = "11:00", .trip_id = "3"}};

  Translator t = make_translator();
  Routing R{
    "tests/fixtures/long_walking_times.csv", TransportTable{table, get_time(11, 0).get_sys_time()}, sf.value(), t,
    RoutingOptions{}
  };
  RouteData result = R.find_route("A", "B", get_time(9, 50));

  ASSERT_EQ("A", result.start_stop);
  ASSERT_EQ("B", result.end_stop);
  ASSERT_EQ("09:50:00", result.start_time);
  ASSERT_EQ("11:00:00", result.end_time);
  ASSERT_EQ(4, result.route_proper.size());

  ASSERT_EQ("A", result.route_proper[0].stop_id);
  ASSERT_EQ("C", result.route_proper[1].stop_id);
  ASSERT_EQ("C", result.route_proper[2].stop_id);
  ASSERT_EQ("B", result.route_proper[3].stop_id);

  ASSERT_EQ("10:00:00", result.route_proper[0].time);
  ASSERT_EQ("10:20:00", result.route_proper[1].time);
  ASSERT_EQ("10:30:00", result.route_proper[2].time);
  ASSERT_EQ("11:00:00", result.route_proper[3].time);
}

TEST_F(DijkstraTest, AlgorithmPicksDirectTripOverTransfer) {
  std::unordered_map<stopPair, std::vector<TransportTable::Trip>, PairHash> table{};

  table[{"A", "B"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "10:30", .trip_id = "2"}};
  table[{"B", "C"}] =
      {{.time_stop1 = "10:30", .time_stop2 = "11:00", .trip_id = "3"}};
  table[{"A", "C"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "11:00", .trip_id = "1"}};

  Translator t = make_translator();
  Routing R{
    "tests/fixtures/long_walking_times.csv", TransportTable{table, get_time(11, 0).get_sys_time()}, sf.value(), t,
    RoutingOptions{}
  };
  RouteData result = R.find_route("A", "C", get_time(9, 50));

  ASSERT_EQ("A", result.start_stop);
  ASSERT_EQ("C", result.end_stop);
  ASSERT_EQ("09:50:00", result.start_time);
  ASSERT_EQ("11:00:00", result.end_time);
  ASSERT_EQ(2, result.route_proper.size());

  ASSERT_EQ("A", result.route_proper[0].stop_id);
  ASSERT_EQ("C", result.route_proper[1].stop_id);

  ASSERT_EQ("10:00:00", result.route_proper[0].time);
  ASSERT_EQ("11:00:00", result.route_proper[1].time);
}

TEST_F(DijkstraTest, AlgorithmThrowsForUnreachableTarget) {
  std::unordered_map<stopPair, std::vector<TransportTable::Trip>, PairHash> table{};

  table[{"A", "B"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "10:30", .trip_id = "2"}};
  table[{"B", "C"}] =
      {{.time_stop1 = "10:30", .time_stop2 = "11:00", .trip_id = "3"}};
  table[{"A", "C"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "11:00", .trip_id = "1"}};

  Translator t = make_translator();
  Routing R{
    "tests/fixtures/long_walking_times.csv", TransportTable{table, get_time(11, 0).get_sys_time()}, sf.value(), t,
    RoutingOptions{}
  };
  ASSERT_THROW(R.find_route("A", "F", get_time(9, 50)), std::invalid_argument);
}

TEST_F(DijkstraTest, TravelTimeIsZeroForStartEqualToTarget) {
  std::unordered_map<stopPair, std::vector<TransportTable::Trip>, PairHash> table{};

  table[{"A", "B"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "10:30", .trip_id = "2"}};
  table[{"B", "C"}] =
      {{.time_stop1 = "10:30", .time_stop2 = "11:00", .trip_id = "3"}};
  table[{"A", "C"}] =
      {{.time_stop1 = "10:00", .time_stop2 = "11:00", .trip_id = "1"}};

  Translator t = make_translator();
  Routing R{
    "tests/fixtures/long_walking_times.csv", TransportTable{table, get_time(11, 0).get_sys_time()}, sf.value(), t,
    RoutingOptions{}
  };

  RouteData result = R.find_route("A", "A", get_time(9, 50));

  ASSERT_EQ("A", result.start_stop);
  ASSERT_EQ("A", result.end_stop);
  ASSERT_EQ("09:50:00", result.start_time);
  ASSERT_EQ("09:50:00", result.end_time);
  ASSERT_EQ(0, result.route_proper.size());
}
