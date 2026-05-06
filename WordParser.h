#pragma once
#include <mutex>
#include <thread>
#include <queue>
#include <iostream>
#include <string>
#include <locale>
#include <cstdint>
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

namespace WordParser {

    inline uint32_t MinOccurr = 3;
    inline uint8_t MaxWordLen = 28;

    static uint8_t lowChars[27] = "abcdefghijklmnopqrstuvwxyz";
    static uint8_t lowCharsE[32] = "àáâãäåæçèéêëìíîïðñòóôõö×øùúûüýþ";

    static phmap::flat_hash_set<std::string> comWords = {
        "which", "whose", "while", "where", "those", "should", "would", "could", "else", "like", "some", "been", "will", "your", "there", "their", "them", "they", "said", "very",
        "with", "what", "when", "have", "were", "went", "well", "much", "this", "that", "then", "than", "and", "the", "but", "can", "not", "one", "out",
        "from", "also", "just", "into", "has", "for", "any", "get", "who", "you", "had", "our", "why", "how", "own", "too", "its", "did", "are", "was",
        "his", "him", "her", "she", "he", "am", "on", "to", "be", "do", "it", "is", "at", "in", "or", "so", "my", "of", "we", "as", "by", "if", "me", "an", "us", "up", "no",
        "Which", "Whose", "While", "Where", "Those", "Should", "Would", "Could", "Else", "Like", "Some", "Been", "Will", "Your", "There", "Their", "Them", "They", "Said", "Very",
        "With", "What", "When", "Have", "Were", "Went", "Well", "Much", "This", "That", "Then", "Than", "And", "The", "But", "Can", "Not", "One", "Out",
        "From", "Also", "Just", "Into", "Has", "For", "Any", "Get", "Who", "You", "Had", "Our", "Why", "How", "Own", "Too", "Its", "Did", "Are", "Was",
        "His", "Him", "Her", "She", "He", "Am", "On", "To", "Be", "Do", "It", "Is", "At", "In", "Or", "So", "My", "Of", "We", "As", "By", "If", "Me", "An", "Us", "Up", "No",
        "shouldn't", "wouldn't", "couldn't", "wasn't", "didn't", "you're", "don't", "can't", "that's", "it's", "he'd", "she'd",
        "Shouldn't", "Wouldn't", "Couldn't", "Wasn't", "Didn't", "You're", "Don't", "Can't", "That's", "It's", "He'd", "She'd", "I'll", "I'm", "I'd"
    };

    inline std::wstring_convert<std::codecvt_utf8<char32_t>,char32_t> cv_u8_u32;

    inline bool IsUTF8orASCII(const std::string& file_str)
    {
        uint8_t* chars = (uint8_t*)file_str.c_str();

        if ((chars[0] == 0xFF && chars[1] == 0xFE) || (chars[0] == 0xFE && chars[1] == 0xFF)) {
            //std::cout << "File seems to use UTF16 or UTF32" << std::endl;
            return false;
        }

        //std::cout << "File seems to use UTF8 or ASCII" << std::endl;
        return true;
    }

    inline std::string U32ToU8(const std::u32string& str)
    {
        return cv_u8_u32.to_bytes(str);
    }

    inline std::u32string U8ToU32(const std::string& str)
    {
        return cv_u8_u32.from_bytes(str);
    }

    inline std::string UTF8Encode(const std::string& str)
    {
        std::string result;
        result.reserve(str.size()+2);

        for (const uint8_t c : str) {
            if (c > 191) {
                result.push_back(195);
                result.push_back(c-64);
            } else if (c > 127) {
                result.push_back(194);
                result.push_back(c);
            } else {
                result.push_back(c);
            }
        }

        return result;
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
        if (c < 65) {
            return false;
        } else if ((c > 64 && c < 91) || (c > 96 && c < 123)) {
            return true;
        } else if ((c > 191 && c < 256) && (c != 215 && c != 247)) {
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

    inline bool IsCap(const uint8_t& c) {
        return c > 64 && c < 91;
    }

    inline bool IsCapE(const uint8_t& c) {
        return c > 191 && c < 222;
    }

    inline bool IsCap2(const uint8_t& c)
    {
        return IsCap(c) || IsCapE(c);
    }

    inline uint8_t LowerChar(const uint8_t& c) {
        if (IsCap(c)) {
            return lowChars[c-65];
        } else if (IsCapE(c)) {
            return lowCharsE[c-192];
        }

        return c;
    }

    inline void LowerWord(std::string& word) {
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
        std::string result;
        std::u32string u32str(U8ToU32(word));

        if (IsAlpha(u32str[0]))
            result.push_back(u32str[0]);

        if (u32str.length() == 1) return UTF8Encode(result);

        for (size_t i=1; i < u32str.size()-1; ++i) {
            char32_t& c(u32str[i]);

            if (IsAlpha(c) || IsJoin(c)) {
                result.push_back(c);
            } else if (c != 46) {
                result.clear();
                return result;
            }
        }

        if (IsAlpha(u32str[u32str.length()-1]))
            result.push_back(u32str[u32str.length()-1]);

        return UTF8Encode(result);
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
                    prevRow[j] + 1,           // Deletion
                    currRow[j - 1] + 1,       // Insertion
                    prevRow[j - 1] + substitutionCost // Substitution
                });
            }

            // Swap the current row to become the previous row for the next iteration
            std::swap(prevRow, currRow);
        }

        // The distance is in the last element of the last computed row (which is now prevRow)
        return prevRow[n];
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
                    fileText = cv_u8_u32.from_bytes(fileStr.data());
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
                fileText = cv_u8_u32.from_bytes(fileStr.data());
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
                fileText = cv_u8_u32.from_bytes(fileStr.data());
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

    inline void SaveWordWeb(phmap::parallel_flat_hash_map<std::string, WordMaps>& words, std::string word_file, phmap::parallel_flat_hash_set<std::string>& good_words, uint32_t max_links=32)
    {
        phmap::parallel_flat_hash_map<std::string, uint32_t> wordMap;
        std::vector<std::string> wordVec;
        std::vector<std::string> badVec;
        uint32_t aCount, bCount;
        uint32_t counter = 0;

        for (auto& entry : words) {
            if (entry.second.count >= MinOccurr) {
                wordMap[entry.first] = 0;
            }
        }

        for (auto& entry : wordMap) {
            const WordMaps& wdata(words[entry.first]);
            aCount = 0;
            bCount = 0;

            for (const auto& bentry : wdata.before)
                if (wordMap.contains(bentry.first)) bCount++;

            for (const auto& aentry : wdata.after)
                if (wordMap.contains(aentry.first)) aCount++;

            if (aCount == 0 || bCount == 0)
                badVec.emplace_back(entry.first);
        }

        for (const std::string& word : badVec)
            wordMap.erase(word);

        wordVec.reserve(wordMap.size());

        for (auto& entry : wordMap)
            wordVec.emplace_back(entry.first);

        std::sort(wordVec.begin(), wordVec.end());

        for (auto& word : wordVec)
            wordMap[word] = counter++;

        std::ofstream outFile(word_file);

        if (!outFile.is_open())
             HandleFatalError("Failed to create "+word_file);

        outFile << wordVec.size() << std::endl;

        std::vector<std::pair<uint32_t,uint32_t>> before;
        std::vector<std::pair<uint32_t,uint32_t>> after;

        auto sortFunc = [](auto &left, auto &right) {
            return left.second > right.second;
        };

        for (const auto& word : wordVec)
        {
            const WordMaps& wdata(words[word]);

            before.clear();
            after.clear();

            for (const auto& bp : wdata.before) {
                if (wordMap.contains(bp.first))
                    before.emplace_back(std::make_pair(wordMap[bp.first], bp.second));
            }

            for (const auto& ap : wdata.after) {
                if (wordMap.contains(ap.first))
                    after.emplace_back(std::make_pair(wordMap[ap.first], ap.second));
            }

            std::sort(before.begin(), before.end(), sortFunc);
            std::sort(after.begin(), after.end(), sortFunc);

            if (before.size() > max_links) before.resize(max_links);
            if (after.size() > max_links) after.resize(max_links);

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

    inline void GenSimWords(phmap::parallel_node_hash_map<std::string, WP_PQ>& sim_words, std::vector<std::pair<std::string, uint32_t>>& word_vec,
                            phmap::parallel_flat_hash_map<std::string, std::pair<uint32_t,WordLinks>>& word_map)
    {
        std::cout << "Building word sets ... " << std::endl;
        phmap::parallel_flat_hash_map<std::string, WordSets> wordSets;
        const uint32_t batchSize = std::ceil(word_vec.size() / 8.0);
        std::mutex mapMutex;

        for (const auto& entry : word_vec)
        {
            const std::string& word(entry.first);
            const WordLinks& links(word_map.at(word).second);

            WordSets& ws(wordSets[word]);

            for (const auto& b : links.before)
                ws.before[b.first] = b.second;

            for (const auto& a : links.after)
                ws.after[a.first] = a.second;
        }

        std::cout << "Computing word similarities for " << word_vec.size() << " words ... " << std::endl;

        auto threadFunc = [&mapMutex, &sim_words, &word_vec, &word_map, &wordSets, &batchSize] (const uint32_t thread_id) {

            uint32_t wordIndex, wordSim;
            uint32_t start = (batchSize * thread_id);

            for (uint32_t i=0; i < batchSize; ++i)
            {
                wordIndex = start + i;
                if (wordIndex >= word_vec.size()) break;
                const auto& entry1(word_vec[wordIndex]);
                const WordSets& ws1(wordSets.at(entry1.first));

                mapMutex.lock();
                auto& wordSims(sim_words[entry1.first]);
                mapMutex.unlock();

                if (i % 100 == 0) {
                    std::lock_guard<std::mutex> guard(mapMutex);
                    std::cout << "Thread " << thread_id << " progress: " << (i / (float)batchSize) * 100.f << "%" << std::endl;
                }

                for (const auto& entry2 : word_map)
                {
                    const WordSets& ws2(wordSets.at(entry2.first));

                    if (&ws1 == &ws2) continue;

                    wordSim = 0;

                    for (const auto& entry : ws2.before) {
                        if (WordParser::comWords.contains(word_vec[entry.first].first)) continue;
                        if (ws1.before.contains(entry.first)) wordSim++;
                    }

                    for (const auto& entry : ws2.after) {
                        if (WordParser::comWords.contains(word_vec[entry.first].first)) continue;
                        if (ws1.after.contains(entry.first)) wordSim++;
                    }

                    if (wordSim < 2) continue;

                    if (wordSims.size() < 16) {
                        wordSims.emplace(std::make_pair(wordSim, entry2.second.first));
                    } else if (wordSim > wordSims.top().first) {
                        wordSims.pop();
                        wordSims.emplace(std::make_pair(wordSim, entry2.second.first));
                    }
                }
            }
        };

        std::thread* threads[8];

        for (uint32_t i=0; i < 8; ++i)
            threads[i] = new std::thread(threadFunc, i);

        for (uint32_t i=0; i < 8; ++i) {
            threads[i]->join();
            delete threads[i];
        }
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
