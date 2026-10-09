#include "WordParser.h"
#include <clocale>
#ifdef __WIN32__
#include <windows.h>
#endif

// True if a locale name (as returned by setlocale) uses UTF-8 encoding
inline bool IsUtf8Locale(const char* name)
{
	if (!name) return false;
	const std::string lowName(StrToLower(std::string(name)));
	return lowName.find("utf-8") != std::string::npos || lowName.find("utf8") != std::string::npos;
}

// Sets a UTF-8 LC_CTYPE (needed by the UTF-8 conversion functions), preferring the user's environment locale.
// Only LC_CTYPE is changed so number formatting stays the same.
inline bool EnsureUtf8Ctype()
{
	if (IsUtf8Locale(std::setlocale(LC_CTYPE, nullptr)))
		return true;

	// setlocale returns nullptr on failure and may succeed with a non UTF-8 locale, so check each result
	for (const char* name : { "", "C.UTF-8", "en_US.UTF-8", ".UTF-8" })
		if (IsUtf8Locale(std::setlocale(LC_CTYPE, name))) return true;

	return false;
}

int main(int argc, char *argv[])
{
	if (!EnsureUtf8Ctype()) {
		std::cout << "No UTF-8 locale available. Closing application." << std::endl;
		exit(EXIT_FAILURE);
	}

	#ifdef __WIN32__
	SetConsoleOutputCP(CP_UTF8);
	#endif

	std::string dataDir, wordFile;

	if (argc > 1) {
		dataDir = std::string(argv[1]);
		wordFile = std::string(argv[2]);
	} else {
		if (argc == 0) {
			std::cout << "Data directory not specified" << std::endl;
			exit(EXIT_SUCCESS);
		} else {
			dataDir.assign(argv[0]);
		}

		dataDir = dataDir.substr(0, dataDir.find_last_of("/\\")+1);
		wordFile = dataDir + "wordweb.bin";
	}

	/*std::cout << "Loading text files from " << dataDir << std::endl;
	WordParser::MinOccurr = 42;
	phmap::parallel_flat_hash_map<std::string, WordMaps> words;
	WordParser::GenEnglishWordWeb(words, dataDir);
	WordParser::SaveWordWebBin(words, "english_wordweb.bin");*/

	std::cout << "Loading word web from " << wordFile << std::endl;
	phmap::parallel_flat_hash_map<std::string, std::pair<uint32_t,WordLinks>> wordMap;
	std::vector<std::pair<std::string, uint32_t>> wordVec;
	WordParser::LoadWordWebBin(wordMap, wordVec, wordFile);

	phmap::parallel_node_hash_map<std::string, WP_PQ> simWords;
	WordParser::GenSimWords(simWords, wordVec, wordMap);
	WordParser::SaveSimWordsBin(simWords, "english_wordsims.bin");

	std::cout << "Finished" << std::endl;
	exit(EXIT_SUCCESS);
}
