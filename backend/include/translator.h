#ifndef BUSFINDER_BACKEND_TRANSLATOR_H
#define BUSFINDER_BACKEND_TRANSLATOR_H
#include <string>
#include <pqxx/pqxx>
#include <unordered_map>


class Translator {
public:
  std::string get_human_line(const std::string &input);
  std::string get_human_stop_name(const std::string &input);
  Translator();
  Translator(Translator &&) noexcept;
  std::unordered_map<std::string, std::string> stop_name;

private:
  static inline std::string test_query1 = R"(
                SELECT stop_id, stop_name, stop_desc FROM stops
                )";
  static inline std::string test_query2 = R"(
                SELECT DISTINCT t.trip_id, r.route_long_name
                FROM trips t
                JOIN routes r ON t.route_id = r.route_id;
                )";

  std::optional<pqxx::connection> connection_;
  std::unordered_map<std::string, std::string> line_;
  void generate_names();
  void generate_lines();
  std::vector<std::tuple<std::string, std::string, std::string> > stops_{};
  std::vector<std::pair<std::string, std::string> > names_{};

public:
  /**
   * Strictly for testing
   * @param stops - a vector with tuples containing stop_id, stop_name and stop_desc parameters
   * @param names - a vector containing pairs of trip_id, route_long_name
   */
  Translator(std::vector<std::tuple<std::string, std::string, std::string> > stops,
             std::vector<std::pair<std::string, std::string> > names);
};
#endif //BUSFINDER_BACKEND_TRANSLATOR_H
