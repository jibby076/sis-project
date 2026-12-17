#ifndef SIS_CLI_H
#define SIS_CLI_H

#include <map>
#include <set>
#include <string>
#include <vector>

namespace sis {

using Options = std::map<std::string, std::string>;

// Parses "--key value" pairs. Returns false and sets `error` when the input
// has an unknown option, a missing value, a repeated option or a stray word.
bool parse_options(const std::vector<std::string>& args,
                   const std::set<std::string>& allowed, Options& out,
                   std::string& error);

// Runs one command (add, list, update, delete, help).
// Returns 0 on success, 1 on a database or lookup problem, 2 on bad input.
int run(const std::vector<std::string>& args);

}  // namespace sis

#endif  // SIS_CLI_H
