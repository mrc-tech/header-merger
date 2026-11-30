/*****************************************
              Header Merger
         2021-2026 Andrea Marchi
This program merges multiple nested header
files into a single one.
Includes all the header files into quotes
i.e. #include "fileName.h"

compile: g++ -std=c++17 -O2 -s -Wall -Wextra header_merger.cpp -o header_merger
******************************************/
#include <filesystem>
#include <iostream>
#include <cstring>
#include <vector>

#include "parser.h"

namespace fs = std::filesystem;
using namespace std;

#define HEADER_MERGER_VERSION  "v0.3-beta"


void print_usage() {
    cout << "Header Merger " << HEADER_MERGER_VERSION;
	cout << " - (c) 2021-2026 Marchi Technology" << endl << endl;
	cout << "   Merges multiple header files into a single one" << endl << endl;
	cout << "Usage: header_merger (input_fileName) [-o <output_fileName>]" << endl << endl;
	cout << "   if no output_fileName is provided default file name is the one with" << endl;
	cout << "   \"_merged\" at the end" << endl;
}


int main(int argc, char **argv)
{
	if(argc < 2){
		// no parameters given
		print_usage();
		#ifdef __WIN32
		cout << endl;
		system("pause");
		#endif
		return 0;
	}
	
	fs::path input_path;
	fs::path output_path;
	bool has_custom_output = false;
	
	// Parsing sicuro degli argomenti CLI
	for(int i=1; i<argc; ++i){
		std::string arg = argv[i];
		if(arg=="-h" || arg=="--help"){
			print_usage();
			return 0;
		}else if(arg=="-o"){
			if(i+1 < argc){
				output_path = argv[++i];
				has_custom_output = true;
			}else{
				std::cerr << "Errore: l'opzione -o richiede un nome file.\n";
				return 1;
			}
		}else if(input_path.empty()) input_path = arg;
		else{
			std::cerr << "Argomento non riconosciuto: " << arg << "\n";
			return 1;
		}
	}
	
	if(input_path.empty()){
		std::cerr << "Errore: nessun file di input specificato.\n";
		return 1;
	}
	
	// Genera il nome di output gestendo qualsiasi estensione (.h, .hpp, .hxx, ecc.)
	if(!has_custom_output){
		output_path = input_path;
		std::string stem = output_path.stem().string();
		std::string ext = output_path.extension().string();
		output_path.replace_filename(stem + "_merged" + ext);
	}
	
	HeaderMerger merger;
	if(!merger.merge(input_path, output_path)) return 1;
    
    std::cout << "Merge completato con successo: " << output_path.string() << "\n";
    
	return 0;
}
/*
	TODO:
	
	- Includere molti file header da linea di comando
	
*/
