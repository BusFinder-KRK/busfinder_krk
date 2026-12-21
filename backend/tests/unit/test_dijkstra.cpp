#include <gtest/gtest.h>
#include <chrono>
#include <unordered_map>


#include "routing.h"

namespace {
  using stopPair = std::pair<std::string, std::string>;
  using namespace std::chrono_literals;

  class DijkstraTest : public testing::Test {
  protected:
    std::optional<Routing> R;
    // optional because Routing has no copy assignment, and i cant intialize in initializer list because i need to create the constructor arguments first.

    DijkstraTest() {
      std::unordered_map<stopPair, std::vector<TransportTable::Trip>, PairHash> table{};
      table[{"A", "C"}] =
          {{.time_stop1 = "10:00", .time_stop2 = "11:00", .trip_id = "1"}};

      table[{"A", "B"}] =
          {{.time_stop1 = "10:00", .time_stop2 = "10:30", .trip_id = "2"}};

      table[{"B", "C"}] =
          {{.time_stop1 = "10:40", .time_stop2 = "11:30", .trip_id = "3"}};

      table[{"A", "D"}] =
          {{.time_stop1 = "10:00", .time_stop2 = "10:10", .trip_id = "4"}};

      table[{"D", "B"}] =
          {{.time_stop1 = "10:10", .time_stop2 = "10:20", .trip_id = "5"}};

      const std::unordered_map<std::string, std::pair<double, double> > stops{
        {"A", {0, 0}}, {"B", {0, 1}}, {"C", {1, 0}}, {"D", {0.5, 0.5}}, {"E", {0.4, 0.4}}
      };

      const auto time = get_time(11, 0);
      TransportTable tt{table, time.get_sys_time()};
      StopFinder sf{stops, 3};
      Translator t{
        {{"A", "A", ""}, {"B", "B", ""}, {"C", "C", ""}, {"D", "D", ""}},
        {{"1", "1"}, {"2", "2"}, {"3", "3"}, {"4", "4"}, {"5", "5"}}
      };

      R.emplace("tests/fixtures/long_walking_times.csv", std::move(tt), sf, t);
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

TEST_F(DijkstraTest, DijkstraPicksShortestDirectRoute) {
  RouteData result = R->find_route("A", "C", get_time(9, 50));

  ASSERT_EQ("A", result.start_stop);
  ASSERT_EQ("C", result.end_stop);
  ASSERT_EQ("09:50:00", result.start_time);
  ASSERT_EQ("11:00:00", result.end_time);
}

TEST_F(DijkstraTest, DijkstraPicksTwoShortPathsInsteadOfOneLongerPath) {
  RouteData result = R->find_route("A", "B", get_time(9, 50));

  ASSERT_EQ("A", result.start_stop);
  ASSERT_EQ("B", result.end_stop);
  ASSERT_EQ("09:50:00", result.start_time);
  ASSERT_EQ("10:20:00", result.end_time);
}

