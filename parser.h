#ifndef MRC_PARSER
#define MRC_PARSER

#include <iostream>

#include <filesystem> // per gestire meglio le directory
#include <fstream>
#include <vector>
#include <string>
#include <regex> // per gestire il testo (invece di utils?)
#include <unordered_set>

//#include "utils.h"

namespace fs = std::filesystem;

class HeaderMerger {
public:
    bool merge(const fs::path& entry_file, const fs::path& output_file) {
        included_files_.clear();

        std::ofstream out(output_file);
        if (!out.is_open()) {
            std::cerr << "Errore: impossibile creare il file di output \"" 
                      << output_file.string() << "\"\n";
            return false;
        }

        std::error_code ec;
        fs::path canonical_entry = fs::weakly_canonical(entry_file, ec);
        if (ec) {
            std::cerr << "Errore percorso file iniziale: " << ec.message() << "\n";
            return false;
        }

        // Salviamo generic_string() per compatibilità con std::hash su C++17 / MinGW
        included_files_.insert(canonical_entry.generic_string());

        parse_recursive(out, canonical_entry, true);
        return true;
    }

private:
    std::unordered_set<std::string> included_files_;

    // Uso del delimitatore R"regex(...)regex" per evitare conflitti con )" interno
    inline static const std::regex include_regex_{
        R"regex(^\s*#\s*include\s*"([^"]+)"\s*(?://.*|/\*.*\*/\s*)?$)regex"
    };
    inline static const std::regex pragma_once_regex_{
        R"regex(^\s*#\s*pragma\s+once\s*(?://.*|/\*.*\*/\s*)?$)regex"
    };

    void parse_recursive(std::ofstream& out, const fs::path& current_file, bool is_root = false) {
        std::ifstream input(current_file);
        if (!input.is_open()) {
            std::cerr << "Attenzione: file \"" << current_file.string() << "\" non trovato.\n";
            return;
        }

        if (!is_root) {
            out << "// --- BEGIN: " << current_file.filename().string() << " ---\n";
        }

        fs::path parent_dir = current_file.parent_path();
        std::string line;
        std::smatch match;

        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }

            if (std::regex_match(line, pragma_once_regex_)) {
                continue;
            }

            if (std::regex_match(line, match, include_regex_)) {
                std::string included_rel = match[1].str();
                std::error_code ec;
                fs::path target_path = fs::weakly_canonical(parent_dir / included_rel, ec);

                if (ec) {
                    std::cerr << "Errore nella risoluzione del percorso \"" 
                              << included_rel << "\": " << ec.message() << "\n";
                    continue;
                }

                if (included_files_.insert(target_path.generic_string()).second) {
                    parse_recursive(out, target_path, false);
                }
                continue;
            }

            out << line << '\n';
        }

        if (!is_root) {
            out << "// --- END: " << current_file.filename().string() << " ---\n";
        }
    }
};

#endif // MRC_PARSER_H
