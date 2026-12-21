#include "translator.h"

#include <utility>
#include "config.h"


/**
 * Default constructor which connects to the database.
 */
Translator::Translator() {
  Config::load();
  connection_.emplace(Config::connection_string);
  pqxx::work transaction{*connection_};
  auto r1 = transaction.exec(test_query1);
  auto r2 = transaction.exec(test_query2);
  names_.reserve(r1.size());
  stops_.reserve(r2.size());
  std::ranges::transform(r1, std::back_inserter(stops_),
                         [](const auto &row) {
                           return row.template as<std::string, std::string, std::string>();
                         });
  std::ranges::transform(r2, std::back_inserter(names_),
                         [](const auto &row) {
                           return std::make_pair(row[0].template as<std::string>(),
                                                 row[1].template as<std::string>());
                         });
  transaction.commit();
  generate_names();
  generate_lines();
}

Translator::Translator(std::vector<std::tuple<std::string, std::string, std::string> > stops,
                       std::vector<std::pair<std::string, std::string> > names) : stops_{std::move(stops)},
  names_{std::move(names)} {
  generate_names();
  generate_lines();
}

Translator::Translator(Translator &&o) noexcept : line_{std::move(o.line_)}, stop_name{std::move(o.stop_name)},
                                                  connection_{std::move(o.connection_)} {
}

void Translator::generate_names() {
  for (const auto &[stopid, name, num]:
       stops_) {
    stop_name[stopid] = name + " " + num;
  }
}

void Translator::generate_lines() {
  for (const auto &[service, route_id]:
       names_) {
    line_[service] = route_id;
  }
  line_["walk"] = "walk";
  line_["start"] = "start";
  line_["end"] = "end";
  line_["walk - safety net"] = "walk";
}

std::string Translator::get_human_line(const std::string &input) {
  return line_[input];
}

std::string Translator::get_human_stop_name(const std::string &input) {
  return stop_name[input];
}
