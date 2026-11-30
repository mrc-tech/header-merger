#ifndef MRC_PARSER
#define MRC_PARSER

#include <iostream>

#include <filesystem> // per gestire meglio le directory
#include <fstream>
#include <vector>
#include <string>
#include <regex> // per gestire il testo (invece di utils?)
#include <unordered_set>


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

        included_files_.insert(canonical_entry.generic_string());
        parse_recursive(out, canonical_entry, true);
        return true;
    }

private:
    std::unordered_set<std::string> included_files_;

    // Ora che i commenti vengono rimossi prima del match, le regex sono molto più pulite
    inline static const std::regex include_regex_{
        R"regex(^\s*#\s*include\s*\"([^\"]+)\"\s*$)regex"
    };
    inline static const std::regex pragma_once_regex_{
        R"regex(^\s*#\s*pragma\s+once\s*$)regex"
    };

    // Restituisce una copia della riga senza commenti, aggiornando lo stato multiriga
    static std::string strip_comments(const std::string& line, bool& in_block_comment) {
        std::string clean;
        clean.reserve(line.size());

        bool in_string = false;
        bool in_char = false;

        for (size_t i = 0; i < line.size(); ++i) {
            char c = line[i];
            char next = (i + 1 < line.size()) ? line[i + 1] : '\0';

            // 1. Se siamo dentro un commento multiriga /* ... */
            if (in_block_comment) {
                if (c == '*' && next == '/') {
                    in_block_comment = false;
                    clean.push_back(' '); // Sostituisce il commento con uno spazio separatore
                    ++i; // Salta '/'
                }
                continue;
            }

            // 2. Se siamo dentro una stringa "..." o un carattere '...'
            if (in_string) {
                clean.push_back(c);
                if (c == '\\' && next != '\0') {
                    clean.push_back(next); // Gestisce escape come '\"' o '\\'
                    ++i;
                } else if (c == '"') {
                    in_string = false;
                }
                continue;
            }

            if (in_char) {
                clean.push_back(c);
                if (c == '\\' && next != '\0') {
                    clean.push_back(next);
                    ++i;
                } else if (c == '\'') {
                    in_char = false;
                }
                continue;
            }

            // 3. Controllo inizio commenti o stringhe
            if (c == '/' && next == '/') {
                // Commento su singola riga: ignora tutto il resto della riga
                break;
            }
            if (c == '/' && next == '*') {
                in_block_comment = true;
                ++i; // Salta '*'
                continue;
            }
            if (c == '"') {
                in_string = true;
                clean.push_back(c);
                continue;
            }
            if (c == '\'') {
                in_char = true;
                clean.push_back(c);
                continue;
            }

            clean.push_back(c);
        }

        return clean;
    }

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
        bool in_block_comment = false; // Stato locale per questo singolo file

        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }

            // Ottiene la riga senza commenti per l'analisi delle direttive
            std::string clean_line = strip_comments(line, in_block_comment);

            if (std::regex_match(clean_line, pragma_once_regex_)) {
                continue;
            }

            if (std::regex_match(clean_line, match, include_regex_)) {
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

            // Scrive la riga ORIGINALE (preservando i commenti dell'autore)
            out << line << '\n';
        }

        if (!is_root) {
            out << "// --- END: " << current_file.filename().string() << " ---\n";
        }
    }
};

#endif // MRC_PARSER_H
