#pragma once
#include <mutex>
#include <thread>
#include <atomic>
#include <queue>
#include <iostream>
#include <string>
#include <locale>
#include <limits>
#include <cmath>
#include <cstdint>
#include <bit>
#include <cuchar>
#include <cerrno>
#include <cwctype>
#include <unordered_set>
#include <parallel_hashmap/phmap.h>
#include "FileExt.h"

#define WP_PQ std::priority_queue<std::pair<float,uint32_t>, std::vector<std::pair<float,uint32_t>>, std::greater<std::pair<float,uint32_t>>>

struct WordMaps {
	phmap::flat_hash_map<std::string, uint32_t> before;
	phmap::flat_hash_map<std::string, uint32_t> after;
	uint32_t count;
};

struct WordLinks {
	std::vector<std::pair<uint32_t, uint32_t>> before;
	std::vector<std::pair<uint32_t, uint32_t>> after;
};

struct WordSets {
	phmap::flat_hash_map<uint32_t, uint32_t> before;
	phmap::flat_hash_map<uint32_t, uint32_t> after;
};

// Weighted entry of a sparse vector used by GenSimWords
struct SimFeature {
	uint32_t id;
	float weight;
};

namespace WordParser {

	inline uint32_t MinOccurr = 3;
	inline uint8_t MaxWordLen = 28;

	static uint8_t lowChars[27] = "abcdefghijklmnopqrstuvwxyz";
	static uint8_t lowCharsE[32] = //àáâãäåæçèéêëìíîïðñòóôõö×øùúûüýþ
	{
		224, 225, 226, 227, 228, 229, 230,
		231, 232, 233, 234, 235,
		236, 237, 238, 239, 240, 241,
		242, 243, 244, 245, 246, 215, 248,
		249, 250, 251, 252, 253, 254
	};

	static uint8_t capChars[27] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
	static uint8_t capCharsE[32] = //ÀÁÂÃÄÅÆÇÈÉÊËÌÍÎÏÐÑÒÓÔÕÖ÷ØÙÚÛÜÝÞ
	{
		192, 193, 194, 195, 196, 197, 198,
		199, 200, 201, 202, 203,
		204, 205, 206, 207, 208, 209,
		210, 211, 212, 213, 214, 247, 216,
		217, 218, 219, 220, 221, 222
	};

	inline bool IsUTF8orASCII(const std::string& file_str)
	{
		uint8_t* chars = (uint8_t*)file_str.c_str();

		if ((chars[0] == 0xFF && chars[1] == 0xFE) || (chars[0] == 0xFE && chars[1] == 0xFF))
			return false;

		return true;
	}

	inline std::string U32ToU8(std::u32string_view u32str)
	{
		std::string u8str;
		u8str.reserve(u32str.length() * 2);

		std::mbstate_t state{};
		char buff[4];

		for (char32_t cp : u32str)
		{
			size_t rc = std::c32rtomb(buff, cp, &state);

			if (rc == static_cast<size_t>(-1))
				continue;

			if (rc == 0) {
				u8str.push_back('\0');
			} else {
				u8str.append(buff, rc);
			}
		}

		return u8str;
	}

	inline std::u32string U8ToU32(std::string_view u8str)
	{
		std::u32string u32str;
		u32str.reserve(u8str.length());

		std::mbstate_t state{};
		char32_t cp;

		const char* ptr = u8str.data();
		const char* end = ptr + u8str.length();

		while (ptr < end)
		{
			size_t rc = std::mbrtoc32(&cp, ptr, static_cast<size_t>(end - ptr), &state);

			if (rc == 0) {
				u32str += cp;
				ptr++;
			} else if (rc >= 1 && rc <= 4) {
				u32str += cp;
				ptr += rc;
			} else {
				if (rc == static_cast<size_t>(-3)) u32str += cp;
				std::mbrtoc32(nullptr, nullptr, 0, &state);
				ptr++;
			}
		}

		return u32str;
	}

	inline std::string UTF8Encode(const std::string& str)
	{
		std::u32string u32str;
		u32str.reserve(str.size());
		for (uint8_t byte : str)
			u32str.push_back(static_cast<char32_t>(byte));
		return U32ToU8(u32str);
	}

	inline uint32_t UTF8CharLen(const uint32_t& c)
	{
		if (c < 128) {
			return 1;
		} else if (c < 2048) {
			return 2;
		} else if (c < 65536) {
			return 3;
		} else {//if (c < 1114112) {
			return 4;
		}
	}

	inline bool IsWhiteSpace(const uint32_t& c)
	{
		if (iswspace(c) || iswcntrl(c)) return true;
		return false;
	}

	inline bool IsAlpha(const uint32_t& c)
	{
		if (c < 65 || c > 255) {
			return false;
		} else if ((c > 64 && c < 91) || (c > 96 && c < 123)) {
			return true;
		} else if (c > 191 && (c != 215 && c != 247)) {
			return true;
		}

		return false;
	}

	inline bool IsDigit(const uint32_t& c)
	{
		return c > 47 && c < 58;
	}

	inline bool IsJoin(const uint32_t& c)
	{
		return c == 39 || c == 45;
	}

	inline bool IsEnd(const uint32_t& c)
	{
		return (c == 46 || c == 13 || c == 10 || c == 33 || c == 63);
	}

	inline bool IsEnd2(const uint32_t& a, const uint32_t& c)
	{
		return IsEnd(c) || IsEnd(a);
	}

	inline bool IsCap(const uint8_t& c)
	{
		return c > 64 && c < 91;
	}

	inline bool IsCapE(const uint8_t& c)
	{
		return c > 191 && c < 222;
	}

	inline bool IsCap2(const uint8_t& c)
	{
		return IsCap(c) || IsCapE(c);
	}

	inline bool IsLow(const uint8_t& c) {
		return c > 96 && c < 123;
	}

	inline bool IsLowE(const uint8_t& c) {
		return c > 223 && c < 255;
	}

	inline bool IsLow2(const uint8_t& c)
	{
		return IsLow(c) || IsLowE(c);
	}

	inline uint32_t UpperChar(const uint8_t& c)
	{
		if (IsLow(c)) {
			return capChars[c-97];
		} else if (IsLowE(c)) {
			return capCharsE[c-224];
		}

		return c;
	}

	inline uint8_t LowerChar(const uint8_t& c)
	{
		if (IsCap(c)) {
			return lowChars[c-65];
		} else if (IsCapE(c)) {
			return lowCharsE[c-192];
		}

		return c;
	}

	inline void LowerWord(std::string& word)
	{
		if (word.length() > 1 && IsCap2(word[0])) {

			std::string lowStr(word);
			lowStr[0] = LowerChar(word[0]);

			for (size_t i=1; i < word.size(); ++i) {
				lowStr[i] = LowerChar(word[i]);
				if (word[i] != lowStr[i]) return;
			}

			word = lowStr;
		}
	}

	inline bool UpdateWord(std::string& word, std::string& prev_word, uint32_t& gap_size, bool& is_first_char,
						   bool& is_end, bool& skip_word, const std::u32string& str, const uint32_t& i)
	{
		// a = after, b = before, c = character code
		static char32_t a, b;
		const char32_t& c(str[i]);

		if (is_first_char) {

			if (IsAlpha(c)) {
				if (gap_size > 3) prev_word.clear();
				gap_size = 0;
				if (skip_word) return false;
			} else {
				gap_size++;
				skip_word = false;
				return false;
			}

			is_first_char = false;

			word.assign(1, c);

		} else {

			if (IsJoin(c)) {
				a = (i+1 < str.length()) ? str[i+1] : 13;
				b = (i > 0) ? str[i-1] : 0;
				if (!(IsAlpha(a) && IsAlpha(b))) {
					is_end = IsEnd2(a, c);
					return true;
				}
			} else if (c > 255) {
				skip_word = true;
				is_first_char = true;
				word.clear();
				prev_word.clear();
				return false;
			} else if (!IsAlpha(c)) {
				a = (i+1 < str.length()) ? str[i+1] : 13;
				is_end = IsEnd2(a, c);
				return true;
			}

			word.push_back(c);
		}

		return false;
	}

	inline bool CheckWord(std::string& word, phmap::parallel_flat_hash_set<std::string>& bad_words)
	{
		static phmap::flat_hash_set<char> charSet;
		static uint32_t c, minChars;

		if (word.length() > MaxWordLen) return false;

		if (CountCharStr(word, 39) > 1) return false;
		if (CountCharStr(word, 45) > 3) return false;

		if (word.length() > 5) {

			if (bad_words.contains(word)) return false;

			charSet.clear();
			minChars = std::ceil(word.length() / 3.0f);

			for (const char& c : word)
			{
				charSet.emplace(c);
				if (charSet.size() >= minChars) return true;
			}

		} else if (word.length() > 3) {

			if (bad_words.contains(word)) return false;

			for (c=1; c < word.length(); ++c)
				if (word[0] != word[c]) return true;

		} else {
			return true;
		}

		bad_words.emplace(word);

		return false;
	}

	inline std::string FormatWord(const std::string& word) {
		std::u32string u32str(U8ToU32(word));
		if (u32str.empty()) return "";

		std::u32string result;
		result.reserve(u32str.size());

		if (IsAlpha(u32str[0]))
			result.push_back(u32str[0]);

		if (u32str.length() == 1) return U32ToU8(result);

		for (size_t i=1; i < u32str.size()-1; ++i) {
			const char32_t c = u32str[i];

			if (IsAlpha(c) || IsJoin(c)) {
				result.push_back(c);
			} else if (c != 46) {
				return "";
			}
		}

		if (IsAlpha(u32str.back()))
			result.push_back(u32str.back());

		return U32ToU8(result);
	}

	// This function isn't used by WordParser but may be useful at some point
	inline int LevenshteinDistance(const std::string& s1, const std::string& s2) {
		int m = s1.length();
		int n = s2.length();

		// If one string is empty, the distance is the length of the other
		if (m == 0) return n;
		if (n == 0) return m;

		// Use a vector (dynamic array) to store only two rows of the DP matrix
		std::vector<int> prevRow(n + 1);
		std::vector<int> currRow(n + 1);

		// Initialize the first row (distance from empty string to prefixes of s2)
		for (int j = 0; j <= n; ++j) prevRow[j] = j;

		// Fill the matrix row by row
		for (int i = 1; i <= m; ++i) {
			// The first element in the current row corresponds to the distance from
			// the i-character prefix of s1 to an empty s2, which is i (deletions).
			currRow[0] = i;

			for (int j = 1; j <= n; ++j) {
				// Cost of substitution (0 if characters match, 1 otherwise)
				int substitutionCost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;

				// Calculate the minimum cost of the three possible operations
				currRow[j] = std::min({
					prevRow[j] + 1,		   // Deletion
					currRow[j - 1] + 1,	   // Insertion
					prevRow[j - 1] + substitutionCost // Substitution
				});
			}

			// Swap the current row to become the previous row for the next iteration
			std::swap(prevRow, currRow);
		}

		// The distance is in the last element of the last computed row (which is now prevRow)
		return prevRow[n];
	}

	inline std::vector<std::pair<std::string, uint32_t>> GetCommonWords(std::vector<std::pair<std::string, uint32_t>> word_vec, uint32_t n)
	{
		if (n >= word_vec.size()) return word_vec;

		auto comp = [](const auto& a, const auto& b) { return a.second > b.second; };

		std::nth_element(word_vec.begin(), word_vec.begin() + n, word_vec.end(), comp);

		//std::sort(word_vec.begin(), word_vec.begin() + n, comp);

		return std::vector<std::pair<std::string, uint32_t>>(word_vec.begin(), word_vec.begin() + n);
	}

	inline phmap::flat_hash_set<std::string> CheckFiles(phmap::parallel_flat_hash_set<std::string>& words, std::string data_dir,
														const float& max_uni_frac=0.03f, const float& max_mismatch=0.2f,
														const float& min_avg_len=3.5f, const float& max_avg_len=6.5f)
	{
		std::u32string fileText;
		std::string word, prevWord, fileStr;
		bool isFirstChar, isEnd, skipWord;
		uint32_t matches, mismatches, lenSum, uniNum, gapSize;
		float uniFrac, avgLen, misMatch;

		std::vector<std::string> files(ListFiles(data_dir));
		phmap::flat_hash_set<std::string> result;

		for (const std::string& filePath : files)
		{
			fileStr = ReadFileStr(filePath);

			try {
				if (IsUTF8orASCII(fileStr)) {
					fileText = U8ToU32(fileStr.data());
				} else {
					continue;
				}
			} catch (const std::range_error& e) {
				std::cout << "Corrupt file detected: " << filePath << std::endl;
			}

			matches = 0;
			mismatches = 0;
			lenSum = 0;
			uniNum = 0;
			gapSize = 0;
			isFirstChar = true;
			skipWord = false;

			for (uint32_t i=0; i < fileText.length(); ++i)
			{
				if (fileText[i] > 255) uniNum++;

				if (UpdateWord(word, prevWord, gapSize, isFirstChar, isEnd, skipWord, fileText, i)) {

					isFirstChar = true;

					if (words.contains(word)) {
						lenSum += word.length();
						matches++;
					} else {
						mismatches++;
					}
				}
			}

			uniFrac = (float)uniNum / fileText.length();
			avgLen = (float)lenSum / matches;
			misMatch = (float)mismatches / matches;

			if (uniFrac > max_uni_frac)
				result.emplace(filePath);

			if (avgLen < min_avg_len || avgLen > max_avg_len)
				result.emplace(filePath);

			if (misMatch > max_mismatch)
				result.emplace(filePath);
		}

		return result;
	}

	inline void GenEnglishWordList(phmap::parallel_flat_hash_map<std::string, uint64_t>& words, std::string data_dir, bool lower=false)
	{
		std::u32string fileText;
		std::string word, prevWord, fileStr;
		bool isFirstChar, isEnd, skipWord;
		uint32_t gapSize;

		phmap::parallel_flat_hash_set<std::string> badWords;
		std::vector<std::string> files(ListFiles(data_dir));

		for (const std::string& filePath : files)
		{
			std::cout << "Reading file: " << filePath << std::endl;

			fileStr = ReadFileStr(filePath);

			if (IsUTF8orASCII(fileStr)) {
				fileText = U8ToU32(fileStr.data());
			} else {
				continue;
			}

			gapSize = 0;
			isFirstChar = true;
			skipWord = false;

			for (uint32_t i=0; i < fileText.length(); ++i)
			{
				if (UpdateWord(word, prevWord, gapSize, isFirstChar, isEnd, skipWord, fileText, i)) {

					isFirstChar = true;

					if (lower) LowerWord(word);

					if (words.contains(word)) {
						if (words[word] < UINT32_MAX)
							words[word]++;
					} else if (CheckWord(word, badWords)) {
						words[word] = 1;
					}
				}
			}

			std::cout << "Word Count: " << words.size() << std::endl;
		}
	}

	inline void SaveWordList(phmap::parallel_flat_hash_map<std::string, uint64_t>& words, std::string word_file)
	{
		std::ofstream outFile(word_file);

		if (!outFile.is_open())
			 HandleFatalError("Failed to create "+word_file);

		for (const auto& entry : words) {
			if (entry.second >= MinOccurr)
				outFile << UTF8Encode(entry.first) << std::endl;
		}

		outFile.close();
	}

	inline void SaveWords(phmap::parallel_flat_hash_set<std::string>& words, std::string word_file)
	{
		std::ofstream outFile(word_file);

		if (!outFile.is_open())
			 HandleFatalError("Failed to create "+word_file);

		for (const std::string& entry : words)
				outFile << entry << std::endl;

		outFile.close();
	}

	inline void LoadWordList(phmap::parallel_flat_hash_set<std::string>& words, std::string word_file)
	{
		std::ifstream inFile(word_file);
		std::string line;

		if (!inFile.is_open())
			 HandleFatalError("Failed to open "+word_file);

		while (std::getline(inFile, line))
			words.emplace(line);

		std::cout << "Loaded " << words.size() << " words from " << word_file << std::endl;
	}

	inline void GenEnglishWordWeb(phmap::parallel_flat_hash_map<std::string, WordMaps>& words, std::string data_dir, bool lower=false)
	{
		std::u32string fileText;
		std::string word, prevWord, fileStr;
		bool isFirstChar, isGoodWord, isEnd, skipWord;
		uint32_t gapSize;

		phmap::parallel_flat_hash_set<std::string> badWords;
		std::vector<std::string> files(ListFiles(data_dir));

		for (const std::string& filePath : files)
		{
			std::cout << "Reading file: " << filePath << std::endl;

			fileStr = ReadFileStr(filePath);

			if (IsUTF8orASCII(fileStr)) {
				fileText = U8ToU32(fileStr.data());
			} else {
				continue;
			}

			gapSize = 0;
			isFirstChar = true;
			skipWord = false;
			prevWord.clear();

			for (uint32_t i=0; i < fileText.length(); ++i)
			{
				if (UpdateWord(word, prevWord, gapSize, isFirstChar, isEnd, skipWord, fileText, i)) {

					isFirstChar = true;
					isGoodWord = false;

					if (lower) LowerWord(word);

					if (words.contains(word)) {
						if (words[word].count < UINT32_MAX)
							words[word].count++;
						isGoodWord = true;
					} else if (CheckWord(word, badWords)) {
						words[word].count = 1;
						isGoodWord = true;
					}

					if (isGoodWord) {
						if (!prevWord.empty()) {
							auto& before(words[word].before);
							if (before.contains(prevWord)) {
								before[prevWord]++;
							} else {
								before[prevWord] = 1;
							}
							auto& after(words[prevWord].after);
							if (after.contains(word)) {
								after[word]++;
							} else {
								after[word] = 1;
							}
						}

						if (isEnd) {
							prevWord.clear();
						} else {
							prevWord = word;
						}
					} else {
						prevWord.clear();
					}
				}
			}

			std::cout << "Word Count: " << words.size() << std::endl;
		}
	}

	// Binary file helpers: numbers are stored in little-endian byte order regardless of the host, floats as IEEE 754
	static_assert(std::numeric_limits<float>::is_iec559, "Binary word files require IEEE 754 floats");

	inline void WriteU8(std::ostream& out, const uint8_t value)
	{
		out.put((char)value);
	}

	inline void WriteU32(std::ostream& out, const uint32_t value)
	{
		const char bytes[4] = { (char)value, (char)(value >> 8), (char)(value >> 16), (char)(value >> 24) };
		out.write(bytes, 4);
	}

	inline void WriteF32(std::ostream& out, const float value)
	{
		WriteU32(out, std::bit_cast<uint32_t>(value));
	}

	// Writes a string prefixed by its size in one byte
	inline void WriteStr8(std::ostream& out, const std::string& str)
	{
		if (str.size() > UINT8_MAX)
			HandleFatalError("String too long for binary format: "+str);

		WriteU8(out, (uint8_t)str.size());
		out.write(str.data(), str.size());
	}

	// Reads a whole binary file into memory and parses values from it, exits with an error if the file ends early
	struct BinReader {
		std::string file;
		std::string data;
		size_t pos = 0;

		explicit BinReader(const std::string& file_path) : file(file_path)
		{
			std::ifstream inFile(file_path, std::ios::binary | std::ios::ate);

			if (!inFile.is_open())
				HandleFatalError("Failed to open "+file_path);

			data.resize((size_t)inFile.tellg());
			inFile.seekg(0);

			if (!inFile.read(data.data(), data.size()))
				HandleFatalError("Failed to read "+file_path);
		}

		bool AtEnd() const { return pos >= data.size(); }

		const char* Take(const size_t bytes)
		{
			if (data.size() - pos < bytes)
				HandleFatalError("Unexpected end of file: "+file);

			const char* ptr = data.data() + pos;
			pos += bytes;
			return ptr;
		}

		uint8_t U8() { return (uint8_t)*Take(1); }

		uint32_t U32()
		{
			const uint8_t* b = (const uint8_t*)Take(4);
			return b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
		}

		float F32() { return std::bit_cast<float>(U32()); }

		std::string Str8()
		{
			const uint8_t size = U8();
			return std::string(Take(size), size);
		}
	};

	// Selects the words of a word web to save (count >= MinOccurr with links before and after them to other selected words),
	// sorts them, and maps each word to its index. Words longer than 255 bytes in UTF-8 are excluded (binary format limit).
	inline void IndexWordWeb(const phmap::parallel_flat_hash_map<std::string, WordMaps>& words, std::vector<std::string>& word_vec,
							 phmap::parallel_flat_hash_map<std::string, uint32_t>& index_map)
	{
		std::vector<std::string> badVec;
		uint32_t aCount, bCount;
		uint32_t counter = 0;

		for (const auto& entry : words) {
			if (entry.second.count >= MinOccurr && UTF8Encode(entry.first).size() <= UINT8_MAX)
				index_map[entry.first] = 0;
		}

		for (const auto& entry : index_map) {
			const WordMaps& wdata(words.at(entry.first));
			aCount = 0;
			bCount = 0;

			for (const auto& bentry : wdata.before)
				if (index_map.contains(bentry.first)) bCount++;

			for (const auto& aentry : wdata.after)
				if (index_map.contains(aentry.first)) aCount++;

			if (aCount == 0 || bCount == 0)
				badVec.emplace_back(entry.first);
		}

		for (const std::string& word : badVec)
			index_map.erase(word);

		word_vec.clear();
		word_vec.reserve(index_map.size());

		for (const auto& entry : index_map)
			word_vec.emplace_back(entry.first);

		std::sort(word_vec.begin(), word_vec.end());

		for (const auto& word : word_vec)
			index_map[word] = counter++;
	}

	// Gets the indexed links of a word sorted by count (highest first), limited to max_links per list
	inline void GetWordWebLinks(const WordMaps& wdata, const phmap::parallel_flat_hash_map<std::string, uint32_t>& index_map, const size_t max_links,
								std::vector<std::pair<uint32_t,uint32_t>>& before, std::vector<std::pair<uint32_t,uint32_t>>& after)
	{
		const auto addLinks = [&index_map, max_links](const phmap::flat_hash_map<std::string, uint32_t>& links, std::vector<std::pair<uint32_t,uint32_t>>& result) {
			result.clear();

			for (const auto& link : links) {
				const auto it = index_map.find(link.first);
				if (it != index_map.end())
					result.emplace_back(it->second, link.second);
			}

			std::sort(result.begin(), result.end(), [](const auto& left, const auto& right) { return left.second > right.second; });

			if (result.size() > max_links) result.resize(max_links);
		};

		addLinks(wdata.before, before);
		addLinks(wdata.after, after);
	}

	inline void SaveWordWeb(phmap::parallel_flat_hash_map<std::string, WordMaps>& words, std::string word_file, uint32_t max_links=32)
	{
		phmap::parallel_flat_hash_map<std::string, uint32_t> wordMap;
		std::vector<std::string> wordVec;
		IndexWordWeb(words, wordVec, wordMap);

		std::ofstream outFile(word_file);

		if (!outFile.is_open())
			 HandleFatalError("Failed to create "+word_file);

		outFile << wordVec.size() << std::endl;

		std::vector<std::pair<uint32_t,uint32_t>> before;
		std::vector<std::pair<uint32_t,uint32_t>> after;

		for (const auto& word : wordVec)
		{
			const WordMaps& wdata(words.at(word));
			GetWordWebLinks(wdata, wordMap, max_links, before, after);

			outFile << UTF8Encode(word) << ":" << wdata.count << std::endl;
			outFile << before.size() << std::endl;
			outFile << after.size() << std::endl;

			for (const auto& bp : before)
				outFile << bp.first << ":" << bp.second << std::endl;

			for (const auto& ap : after)
				outFile << ap.first << ":" << ap.second << std::endl;
		}

		outFile.close();

		std::cout << "Saved " << wordVec.size() << " words to " << word_file << std::endl;
	}

	inline void SaveWordWebHalf(phmap::parallel_flat_hash_map<std::string, std::pair<uint32_t,WordLinks>>& word_map,
							std::vector<std::pair<std::string, uint32_t>>& word_vec, std::string word_file, size_t max_links=32)
	{
		std::ofstream outFile(word_file);

		if (!outFile.is_open())
			 HandleFatalError("Failed to create "+word_file);

		outFile << word_vec.size() << std::endl;

		for (const auto& entry : word_vec)
		{
			const WordLinks& links(word_map[entry.first].second);
			size_t linkCount = 0;

			outFile << entry.first << ":" << entry.second << std::endl;
			outFile << std::min(max_links, links.after.size()) << std::endl;

			for (const auto& ap : links.after) {
				outFile << ap.first << ":" << ap.second << std::endl;
				if (++linkCount >= max_links) break;
			}
		}

		outFile.close();
	}

	// Binary word web format (little-endian):
	//   u32 word count, then for each word:
	//   u8 word size, word bytes (UTF-8), u32 word count, u8 before size, u8 after size,
	//   before links (u32 word index, u32 count) ..., after links (u32 word index, u32 count) ...
	// max_links is limited to 255.
	inline void SaveWordWebBin(const phmap::parallel_flat_hash_map<std::string, WordMaps>& words, std::string word_file, uint32_t max_links=32)
	{
		phmap::parallel_flat_hash_map<std::string, uint32_t> wordMap;
		std::vector<std::string> wordVec;
		IndexWordWeb(words, wordVec, wordMap);

		std::ofstream outFile(word_file, std::ios::binary);

		if (!outFile.is_open())
			 HandleFatalError("Failed to create "+word_file);

		const size_t maxLinks = std::min<uint32_t>(max_links, UINT8_MAX);
		std::vector<std::pair<uint32_t,uint32_t>> before;
		std::vector<std::pair<uint32_t,uint32_t>> after;

		WriteU32(outFile, (uint32_t)wordVec.size());

		for (const auto& word : wordVec)
		{
			const WordMaps& wdata(words.at(word));
			GetWordWebLinks(wdata, wordMap, maxLinks, before, after);

			WriteStr8(outFile, UTF8Encode(word));
			WriteU32(outFile, wdata.count);
			WriteU8(outFile, (uint8_t)before.size());
			WriteU8(outFile, (uint8_t)after.size());

			for (const auto& links : { &before, &after }) {
				for (const auto& link : *links) {
					WriteU32(outFile, link.first);
					WriteU32(outFile, link.second);
				}
			}
		}

		if (!outFile.good())
			HandleFatalError("Failed to write "+word_file);

		outFile.close();

		std::cout << "Saved " << wordVec.size() << " words to " << word_file << std::endl;
	}

	// Binary half word web format (little-endian, after links only):
	//   u32 word count, then for each word:
	//   u8 word size, word bytes (UTF-8), u32 word count, u8 after size, after links (u32 word index, u32 count) ...
	// max_links is limited to 255. Links are written in stored order (highest count first when saved by SaveWordWeb*).
	inline void SaveWordWebHalfBin(const phmap::parallel_flat_hash_map<std::string, std::pair<uint32_t,WordLinks>>& word_map,
								   const std::vector<std::pair<std::string, uint32_t>>& word_vec, std::string word_file, size_t max_links=32)
	{
		std::ofstream outFile(word_file, std::ios::binary);

		if (!outFile.is_open())
			HandleFatalError("Failed to create "+word_file);

		const size_t maxLinks = std::min<size_t>(max_links, UINT8_MAX);

		WriteU32(outFile, (uint32_t)word_vec.size());

		for (const auto& [word, count] : word_vec)
		{
			const WordLinks& links(word_map.at(word).second);
			const size_t linkCount = std::min(maxLinks, links.after.size());

			WriteStr8(outFile, word);
			WriteU32(outFile, count);
			WriteU8(outFile, (uint8_t)linkCount);

			for (size_t i=0; i < linkCount; ++i) {
				WriteU32(outFile, links.after[i].first);
				WriteU32(outFile, links.after[i].second);
			}
		}

		if (!outFile.good())
			HandleFatalError("Failed to write "+word_file);

		outFile.close();

		std::cout << "Saved " << word_vec.size() << " words to " << word_file << std::endl;
	}

	inline void LoadWordWeb(phmap::parallel_flat_hash_map<std::string, std::pair<uint32_t,WordLinks>>& word_map,
							std::vector<std::pair<std::string, uint32_t>>& word_vec, std::string word_file)
	{
		std::ifstream inFile(word_file);
		std::vector<std::string> parts;
		std::vector<std::string> aParts;
		std::vector<std::string> bParts;
		std::string line;

		if (!inFile.is_open())
			 HandleFatalError("Failed to open "+word_file);

		std::getline(inFile, line);
		uint32_t counter = 0;
		uint32_t aCount, bCount;
		uint32_t wordCount(stoul(line));
		word_vec.reserve(wordCount);

		while (std::getline(inFile, line)) {

			SplitStr(line, ":", parts);
			wordCount = stoul(parts[1]);

			std::getline(inFile, line);
			bCount = stoul(line);
			std::getline(inFile, line);
			aCount = stoul(line);

			std::pair<uint32_t,WordLinks> links;
			links.second.before.reserve(bCount);
			links.second.after.reserve(aCount);
			links.first = counter++;

			while (bCount-- > 0) {
				std::getline(inFile, line);
				SplitStr(line, ":", bParts);
				links.second.before.emplace_back(std::make_pair(stoul(bParts[0]), stoul(bParts[1])));
				bParts.clear();
			}

			while (aCount-- > 0) {
				std::getline(inFile, line);
				SplitStr(line, ":", aParts);
				links.second.after.emplace_back(std::make_pair(stoul(aParts[0]), stoul(aParts[1])));
				aParts.clear();
			}

			word_map[parts[0]] = links;

			word_vec.emplace_back(std::make_pair(parts[0], wordCount));

			parts.clear();
		}

		inFile.close();

		std::cout << "Loaded " << word_vec.size() << " words from " << word_file << std::endl;
	}

	// Loads a word web saved by SaveWordWebBin (see SaveWordWebBin for the format)
	inline void LoadWordWebBin(phmap::parallel_flat_hash_map<std::string, std::pair<uint32_t,WordLinks>>& word_map,
							   std::vector<std::pair<std::string, uint32_t>>& word_vec, std::string word_file)
	{
		BinReader reader(word_file);
		const uint32_t wordCount = reader.U32();

		word_vec.reserve(word_vec.size() + wordCount);
		word_map.reserve(word_map.size() + wordCount);

		for (uint32_t i=0; i < wordCount; ++i)
		{
			std::string word(reader.Str8());
			const uint32_t count = reader.U32();
			const uint8_t bCount = reader.U8();
			const uint8_t aCount = reader.U8();

			std::pair<uint32_t,WordLinks> links;
			links.first = i;

			for (const auto& [linkVec, linkCount] : { std::pair(&links.second.before, bCount), std::pair(&links.second.after, aCount) }) {
				linkVec->reserve(linkCount);
				for (uint8_t j=0; j < linkCount; ++j) {
					const uint32_t index = reader.U32();
					linkVec->emplace_back(index, reader.U32());
				}
			}

			word_map[word] = std::move(links);
			word_vec.emplace_back(std::move(word), count);
		}

		if (!reader.AtEnd())
			HandleFatalError("Unexpected data at end of "+word_file);

		std::cout << "Loaded " << word_vec.size() << " words from " << word_file << std::endl;
	}

	// Builds a unit-length PPMI-weighted context vector for each word in word_vec (rows in CSR form: the features of
	// word i are features[offsets[i]] to features[offsets[i+1]-1]). Feature id = context_index*2 + side, where side 0
	// means the context word comes before (WordLinks::before) and side 1 means it comes after (WordLinks::after).
	inline void BuildContextVectors(const std::vector<std::pair<std::string, uint32_t>>& word_vec,
									const phmap::parallel_flat_hash_map<std::string, std::pair<uint32_t,WordLinks>>& word_map,
									std::vector<uint32_t>& offsets, std::vector<SimFeature>& features)
	{
		// Context distribution smoothing (Levy et al. 2015): raising context frequencies to a power < 1 reduces the
		// PMI bias towards rare contexts. 0.5 scored best in WordNet-based evaluations (0.4 - 0.75 tested).
		constexpr double alpha = 0.5;
		const uint32_t wordCount = (uint32_t)word_vec.size();

		std::vector<double> ctxPow(wordCount);
		double ctxPowSum = 0.0;

		for (uint32_t i=0; i < wordCount; ++i) {
			ctxPow[i] = std::pow((double)std::max(word_vec[i].second, 1u), alpha);
			ctxPowSum += ctxPow[i];
		}

		offsets.assign(1, 0);
		offsets.reserve(wordCount + 1);
		features.clear();

		for (uint32_t w=0; w < wordCount; ++w)
		{
			const WordLinks& links(word_map.at(word_vec[w].first).second);
			const double wordFreq = std::max(word_vec[w].second, 1u);
			const size_t rowStart = features.size();

			const auto addFeatures = [&](const std::vector<std::pair<uint32_t,uint32_t>>& ctx_links, const uint32_t side) {
				for (const auto& link : ctx_links)
				{
					if (link.first >= wordCount || link.second == 0) continue;

					// PMI(w,c) = log(P(w,c) / (P(w) * P_alpha(c))), only positive values are kept (PPMI)
					const double count = link.second;
					double pmi = std::log(count * ctxPowSum / (wordFreq * ctxPow[link.first]));
					if (pmi <= 0.0) continue;

					// Pantel & Lin discount, dampens the PMI of rare events
					const double minFreq = std::min(wordFreq, (double)std::max(word_vec[link.first].second, 1u));
					pmi *= (count / (count + 1.0)) * (minFreq / (minFreq + 1.0));

					features.push_back({link.first * 2 + side, (float)pmi});
				}
			};

			addFeatures(links.before, 0);
			addFeatures(links.after, 1);

			double norm = 0.0;
			for (size_t j=rowStart; j < features.size(); ++j)
				norm += (double)features[j].weight * features[j].weight;

			if (norm > 0.0) {
				const double scale = 1.0 / std::sqrt(norm);
				for (size_t j=rowStart; j < features.size(); ++j)
					features[j].weight = (float)(features[j].weight * scale);
			}

			offsets.push_back((uint32_t)features.size());
		}
	}

	// Finds the 16 most similar words for every word using the cosine similarity of PPMI-weighted context vectors.
	// Common words are not excluded as contexts, PPMI gives them low (but useful) weights, which helps keep
	// similar words the same part of speech. Scores are in the range (0,1].
	inline void GenSimWords(phmap::parallel_node_hash_map<std::string, WP_PQ>& sim_words, const std::vector<std::pair<std::string, uint32_t>>& word_vec,
							const phmap::parallel_flat_hash_map<std::string, std::pair<uint32_t,WordLinks>>& word_map)
	{
		constexpr size_t maxSims = 16;
		constexpr uint32_t noHub = UINT32_MAX;
		const uint32_t wordCount = (uint32_t)word_vec.size();
		const uint32_t featCount = wordCount * 2;

		if (wordCount == 0) return;

		std::cout << "Building context vectors ... " << std::endl;
		std::vector<uint32_t> vecOffsets;
		std::vector<SimFeature> vecFeatures;
		BuildContextVectors(word_vec, word_map, vecOffsets, vecFeatures);

		// Features shared by many words ("hubs", mostly common words) are not used to find candidates because the cost
		// grows with the square of their frequency, they are only included when computing the score of candidates.
		const uint32_t maxIndexDf = std::max(64u, wordCount / 64);
		std::vector<uint32_t> featDf(featCount, 0);
		std::vector<uint32_t> hubIndex(featCount, noHub);
		uint32_t hubCount = 0;

		for (const SimFeature& feat : vecFeatures)
			featDf[feat.id]++;

		for (uint32_t f=0; f < featCount; ++f)
			if (featDf[f] > maxIndexDf) hubIndex[f] = hubCount++;

		std::cout << "Building context index ... " << std::endl;

		// Inverted index of non-hub features (id = word index), postings of feature f are in [postOffsets[f], postOffsets[f+1])
		std::vector<uint32_t> postOffsets(featCount + 1, 0);

		for (uint32_t f=0; f < featCount; ++f)
			postOffsets[f+1] = postOffsets[f] + (hubIndex[f] == noHub ? featDf[f] : 0);

		std::vector<SimFeature> postings(postOffsets.back());

		// Hub features of each word (id = hub index) stored separately, plus their norms for score upper bounds
		std::vector<uint32_t> hubOffsets(wordCount + 1, 0);
		std::vector<SimFeature> hubFeatures;
		std::vector<float> hubNorms(wordCount, 0.f);
		hubFeatures.reserve(vecFeatures.size() - postings.size());

		{
			std::vector<uint32_t> postPos(postOffsets.begin(), postOffsets.end() - 1);

			for (uint32_t w=0; w < wordCount; ++w)
			{
				double norm = 0.0;

				for (uint32_t j=vecOffsets[w]; j < vecOffsets[w+1]; ++j) {
					const SimFeature& feat(vecFeatures[j]);
					if (hubIndex[feat.id] == noHub) {
						postings[postPos[feat.id]++] = {w, feat.weight};
					} else {
						hubFeatures.push_back({hubIndex[feat.id], feat.weight});
						norm += (double)feat.weight * feat.weight;
					}
				}

				hubOffsets[w+1] = (uint32_t)hubFeatures.size();
				hubNorms[w] = (float)std::sqrt(norm);
			}
		}

		const uint32_t threadCount = std::max(1u, std::thread::hardware_concurrency());
		constexpr uint32_t chunkSize = 64;
		std::vector<WP_PQ> results(wordCount);
		std::atomic<uint32_t> nextWord(0), doneWords(0);
		std::mutex progressMutex;

		std::cout << "Computing word similarities for " << wordCount << " words using " << threadCount << " threads ... " << std::endl;

		auto threadFunc = [&]() {

			std::vector<float> partial(wordCount, 0.f);   // dot product over non-hub features
			std::vector<uint8_t> isCand(wordCount, 0);
			std::vector<float> hubWeights(hubCount, 0.f); // dense hub features of the current word
			std::vector<uint32_t> cands;

			for (;;)
			{
				const uint32_t start = nextWord.fetch_add(chunkSize);
				if (start >= wordCount) break;
				const uint32_t end = std::min(wordCount, start + chunkSize);

				for (uint32_t a=start; a < end; ++a)
				{
					// Candidates are words sharing at least one non-hub feature
					for (uint32_t j=vecOffsets[a]; j < vecOffsets[a+1]; ++j)
					{
						const SimFeature& feat(vecFeatures[j]);
						if (hubIndex[feat.id] != noHub) continue;

						for (uint32_t p=postOffsets[feat.id]; p < postOffsets[feat.id+1]; ++p) {
							const uint32_t b = postings[p].id;
							if (b == a) continue;
							if (!isCand[b]) {
								isCand[b] = 1;
								cands.push_back(b);
							}
							partial[b] += feat.weight * postings[p].weight;
						}
					}

					for (uint32_t j=hubOffsets[a]; j < hubOffsets[a+1]; ++j)
						hubWeights[hubFeatures[j].id] = hubFeatures[j].weight;

					// Cauchy-Schwarz: partial + |hubA|*|hubB| >= exact score, so candidates are scored best bound first
					// and any candidate whose bound can't beat the current worst top score is skipped (exact pruning)
					const float hubNormA = hubNorms[a];
					const auto upperBound = [&](const uint32_t b) { return partial[b] + hubNormA * hubNorms[b]; };
					const size_t seedCount = std::min(cands.size(), (size_t)64);

					std::nth_element(cands.begin(), cands.begin() + seedCount, cands.end(),
						[&](const uint32_t x, const uint32_t y) { return upperBound(x) > upperBound(y); });

					WP_PQ& wordSims(results[a]);

					for (const uint32_t b : cands)
					{
						// small margin covers float rounding between the bound and the exact sum
						if (wordSims.size() >= maxSims && upperBound(b) + 1e-5f <= wordSims.top().first) continue;

						float score = partial[b];
						for (uint32_t j=hubOffsets[b]; j < hubOffsets[b+1]; ++j)
							score += hubWeights[hubFeatures[j].id] * hubFeatures[j].weight;

						if (wordSims.size() < maxSims) {
							wordSims.emplace(score, b);
						} else if (score > wordSims.top().first) {
							wordSims.pop();
							wordSims.emplace(score, b);
						}
					}

					for (const uint32_t b : cands) {
						partial[b] = 0.f;
						isCand[b] = 0;
					}

					for (uint32_t j=hubOffsets[a]; j < hubOffsets[a+1]; ++j)
						hubWeights[hubFeatures[j].id] = 0.f;

					cands.clear();
				}

				// Report progress every 5%
				const uint64_t done = doneWords.fetch_add(end - start) + (end - start);
				const uint64_t prevDone = done - (end - start);

				if (done * 20 / wordCount != prevDone * 20 / wordCount) {
					std::lock_guard<std::mutex> guard(progressMutex);
					std::cout << "Progress: " << (done * 100 / wordCount) << "%" << std::endl;
				}
			}
		};

		std::vector<std::thread> threads;
		threads.reserve(threadCount);

		for (uint32_t i=0; i < threadCount; ++i)
			threads.emplace_back(threadFunc);

		for (auto& thread : threads)
			thread.join();

		for (uint32_t w=0; w < wordCount; ++w)
			sim_words[word_vec[w].first] = std::move(results[w]);
	}

	inline void SaveSimWords(phmap::parallel_node_hash_map<std::string, std::priority_queue<std::pair<float,uint32_t>,
						std::vector<std::pair<float,uint32_t>>, std::greater<std::pair<float,uint32_t>>>>& simWords, std::string word_file)
	{
		std::ofstream outFile(word_file);

		if (!outFile.is_open())
			 HandleFatalError("Failed to create "+word_file);

		std::vector<std::pair<uint32_t,float>> simVec;
		simVec.reserve(16);

		for (auto& wordSims : simWords)
		{
			auto& pq(wordSims.second);

			outFile << wordSims.first << ":" << pq.size() << std::endl;

			while (!pq.empty())
			{
				simVec.emplace_back(std::make_pair(pq.top().second, pq.top().first));
				pq.pop();
			}

			std::reverse(simVec.begin(), simVec.end());

			for (const auto& entry : simVec)
				outFile << entry.first << ":" << entry.second << std::endl;

			simVec.clear();
		}

		outFile.close();
	}

	inline void LoadSimWords(phmap::parallel_flat_hash_map<std::string, std::vector<std::pair<uint32_t,float>>>& simWords, std::string word_file)
	{
		std::ifstream inFile(word_file);
		std::vector<std::string> parts;
		std::string line;

		if (!inFile.is_open())
			 HandleFatalError("Failed to open "+word_file);

		while (std::getline(inFile, line)) {

			parts.clear();
			SplitStr(line, ":", parts);

			if (simWords.contains(parts[0]))
				HandleFatalError("Sim words already contains "+parts[0]);

			std::vector<std::pair<uint32_t,float>>& wordVec(simWords[parts[0]]);
			uint32_t simCount(stoul(parts[1]));
			wordVec.reserve(simCount);

			for (uint32_t i=0; i < simCount; ++i) {
				std::getline(inFile, line);
				parts.clear();
				SplitStr(line, ":", parts);
				wordVec.emplace_back(std::make_pair(stoul(parts[0]), stof(parts[1])));
			}
		}

		inFile.close();
	}

	// Binary sim words format (little-endian), for each word:
	//   u8 word size, word bytes, u8 list size, list of (u32 word index, f32 score) sorted by score (highest first)
	// Unlike SaveSimWords this doesn't empty the priority queues.
	inline void SaveSimWordsBin(const phmap::parallel_node_hash_map<std::string, WP_PQ>& sim_words, std::string word_file)
	{
		std::ofstream outFile(word_file, std::ios::binary);

		if (!outFile.is_open())
			HandleFatalError("Failed to create "+word_file);

		std::vector<std::pair<float,uint32_t>> simVec;

		for (const auto& [word, wordSims] : sim_words)
		{
			if (wordSims.size() > UINT8_MAX)
				HandleFatalError("Too many similar words for binary format: "+word);

			WP_PQ pq(wordSims);
			simVec.resize(pq.size());

			// the queue pops lowest scores first, fill from the back
			for (size_t i=simVec.size(); i-- > 0; pq.pop())
				simVec[i] = pq.top();

			WriteStr8(outFile, word);
			WriteU8(outFile, (uint8_t)simVec.size());

			for (const auto& [score, index] : simVec) {
				WriteU32(outFile, index);
				WriteF32(outFile, score);
			}
		}

		if (!outFile.good())
			HandleFatalError("Failed to write "+word_file);

		outFile.close();
	}

	// Loads sim words saved by SaveSimWordsBin (see SaveSimWordsBin for the format)
	inline void LoadSimWordsBin(phmap::parallel_flat_hash_map<std::string, std::vector<std::pair<uint32_t,float>>>& sim_words, std::string word_file)
	{
		BinReader reader(word_file);

		while (!reader.AtEnd())
		{
			std::string word(reader.Str8());
			const uint8_t simCount = reader.U8();

			if (sim_words.contains(word))
				HandleFatalError("Sim words already contains "+word);

			std::vector<std::pair<uint32_t,float>>& wordVec(sim_words[word]);
			wordVec.reserve(simCount);

			for (uint8_t i=0; i < simCount; ++i) {
				const uint32_t index = reader.U32();
				wordVec.emplace_back(index, reader.F32());
			}
		}
	}

	inline void GenDictMap(std::vector<std::pair<std::string, uint32_t>> words, phmap::parallel_flat_hash_map<std::string, uint32_t>& index_map)
	{
		std::u32string lastWord;

		for (size_t i=0; i < words.size(); ++i)
		{
			std::u32string word(U8ToU32(words[i].first));

			if (word.length() < 2) continue;
			if (word.length() > 2) word.resize(2);

			if (lastWord != word) {
				index_map[U32ToU8(word)] = i;
				lastWord = word;
			}
		}
	}
};
