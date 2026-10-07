#pragma once
#include <cstdlib>
#include <string>
#include <sstream>
#include <algorithm>
#include <functional>
#include <cctype>

inline bool HasLineBreak(const std::string& text)
{
    for (const auto& chr : text)
		if (chr == 10 || chr == 13) return true;

    return false;
}

inline std::size_t CountParagraphs(const std::string& text)
{
    std::size_t paragraphs = 0;
	bool gotBreak = false;

	if (!text.empty() && text[0] != 10 && text[0] != 13)
		paragraphs++;

    for (const auto& chr : text)
		if (chr == 10 || chr == 13) {
			gotBreak = true;
		} else if (gotBreak) {
			gotBreak = false;
			paragraphs++;
		}

    return paragraphs;
}

inline void ReplaceStr(std::string& s, std::string search, std::string replace)
{
    for (size_t pos = 0; ; pos += replace.length()) {
        pos = s.find(search, pos);
		if (pos == std::string::npos) { break; };
        s.erase(pos, search.length());
        s.insert(pos, replace);
    }
}

inline std::string ReplaceStr(const std::string& s, std::string search, std::string replace)
{
    std::string result(s);

    for (size_t pos = 0; ; pos += replace.length()) {
        pos = result.find(search, pos);
		if (pos == std::string::npos) { break; };
        result.erase(pos, search.length());
        result.insert(pos, replace);
    }

    return result;
}

inline std::string& EncodeUriPath(std::string& str) {
    ReplaceStr(str, "%", "%25");
    ReplaceStr(str, " ", "%20");
    ReplaceStr(str, "#", "%23");
    ReplaceStr(str, "?", "%3F");
    ReplaceStr(str, "&", "%26");
    ReplaceStr(str, "=", "%3D");
    ReplaceStr(str, "<", "%3C");
    ReplaceStr(str, ">", "%3E");
    ReplaceStr(str, "`", "%60");
    ReplaceStr(str, "'", "%27");
    ReplaceStr(str, "\"", "%22");
    ReplaceStr(str, "\\", "/");
	return str;
}

inline void EncodeHTML(std::string& str) {
    ReplaceStr(str, "&", "&amp;");
    ReplaceStr(str, "#", "&num;");
    ReplaceStr(str, "<", "&lt;");
    ReplaceStr(str, ">", "&gt;");
    ReplaceStr(str, "'", "&apos;");
    ReplaceStr(str, "\"", "&quot;");
}

inline std::string EncodeHTML(const std::string& str) {
    std::string encodedText(str);
    EncodeHTML(encodedText);
    return encodedText;
}

inline std::size_t CountSubStr(const std::string& text, const std::string& str)
{
    std::size_t pos = 0;
    std::size_t occurrences = 0;

    while ((pos = text.find(str, pos)) != std::string::npos) {
        occurrences++;
        pos += str.length();
    }

    return occurrences;
}

inline std::size_t CountCharStr(const std::string& text, const char& c)
{
    std::size_t occurrences = 0;

    for (const char& chr : text) {
		if (chr == c) occurrences++;
    }

    return occurrences;
}

inline std::size_t CountRepStr(const std::string& text, const std::size_t& len)
{
    std::size_t occurrences = 0;
	std::size_t i, l;

    for (i=0; i+len < text.length(); i += len) {
		for (l=0; l < len; ++l) {
			if (text[i+l] != text[l])
				return occurrences;
		}
		occurrences++;
	}

    return occurrences;
}

inline std::vector<std::string> ExplodeStr(const std::string& text, const std::string sep)
{
    std::vector<std::string> tokens;
    std::size_t start = 0, end = 0;

    while ((end = text.find(sep, start)) != std::string::npos) {
        if (end != start) tokens.emplace_back(text.substr(start, end - start));
        start = end + sep.length();
    }

    if (end != start) {
        if (tokens.empty()) {
            tokens.emplace_back(text);
        } else {
            tokens.emplace_back(text.substr(start));
        }
    }

    return tokens;
}

inline void SplitStr(const std::string& text, const std::string& sep,
                                        std::vector<std::string>& dest)
{
    std::size_t start = 0, end = 0;

    while ((end = text.find(sep, start)) != std::string::npos) {
        if (end != start) dest.emplace_back(text.substr(start, end - start));
        start = end + sep.length();
    }

    if (end != start) {
        if (dest.empty()) {
            dest.emplace_back(text);
        } else {
            dest.emplace_back(text.substr(start));
        }
    }
}

inline std::string JoinStr(const std::vector<std::string>& vec, const std::string& sep)
{
    std::string res;

    for (size_t i = 0; i < vec.size(); ++i)
    {
        res += vec[i];
        if (i < vec.size() - 1)
            res += sep;
    }

    return res;
}

inline std::string& TrimL(std::string& s, const uint8_t c)
{
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [&](uint8_t ch) {
        return c != ch;
    }));

    return s;
}

inline std::string TrimL(const std::string& s, const uint8_t c)
{
	std::string result(s);

    result.erase(result.begin(), std::find_if(result.begin(), result.end(), [&](uint8_t ch) {
        return c != ch;
    }));

    return result;
}

inline std::string& TrimLeft(std::string& s, const std::string& chars)
{
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [&](uint8_t ch) {
        return chars.find(ch) == std::string::npos;
    }));

    return s;
}

inline std::string& TrimR(std::string& s, const uint8_t c)
{
    s.erase(std::find_if(s.rbegin(), s.rend(), [&](uint8_t ch) {
        return c != ch;
    }).base(), s.end());

    return s;
}

inline std::string TrimR(const std::string& s, const uint8_t c)
{
	std::string result(s);

    result.erase(std::find_if(result.rbegin(), result.rend(), [&](uint8_t ch) {
        return c != ch;
    }).base(), result.end());

    return result;
}

inline std::string& TrimRight(std::string& s, const std::string& chars)
{
    s.erase(std::find_if(s.rbegin(), s.rend(), [&](uint8_t ch) {
        return chars.find(ch) == std::string::npos;
    }).base(), s.end());

    return s;
}

inline std::string& TrimLast(std::string& s, const char c)
{
    size_t lastIndex;
    if (s.size() < 2) return s;
    lastIndex = s.size() - 1;
    if (s[lastIndex] == c)
        s.resize(lastIndex);
    return s;
}

inline std::string TrimLast(const std::string& s, const char c)
{
    size_t lastIndex;
	std::string result(s);
    if (s.size() < 2) return result;
    lastIndex = result.size() - 1;
    if (result[lastIndex] == c)
        result.resize(lastIndex);
    return result;
}

inline std::string TrimStr(const std::string& s, const std::string& chars = " \t\n\r")
{
	std::string result(s);
    return TrimLeft(TrimRight(result, chars), chars);
}

inline std::string& TrimStr(std::string& s, const std::string& chars = " \t\n\r")
{
    return TrimLeft(TrimRight(s, chars), chars);
}

inline std::string& StrToUpper(std::string& str)
{
    std::transform(str.begin(), str.end(), str.begin(), ::toupper);
    return str;
}

inline std::string StrToUpper(const std::string& str)
{
	std::string result(str);
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}

inline std::string& StrToLower(std::string& str)
{
    std::transform(str.begin(), str.end(), str.begin(), ::tolower);
    return str;
}

inline std::string StrToLower(const std::string& str)
{
	std::string result(str);
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

inline bool StrStartsWith(const std::string& str, const std::string& start)
{
    if (start.size() > str.size()) return false;
    return std::mismatch(start.begin(), start.end(), str.begin()).first == start.end();
}

inline bool StrEndsWith(const std::string& str, const std::string& end)
{
    if (end.size() > str.size()) return false;
    return std::equal(end.rbegin(), end.rend(), str.rbegin());
}

inline bool StrIsFalse(const std::string& str)
{
	return (str.empty() || str == "0" || StrToUpper(str) == "FALSE");
}

inline bool StrIsTrue(const std::string& str)
{
	return !StrIsFalse(str);
}

inline std::string RandomDigits(const int len)
{
    static const std::string digits1("123456789");
    static const std::string digitsN("0123456789");

    std::string result;
    result.reserve(len);

    result = digits1[rand() % (digits1.length() - 1)];

    for (int i=1; i < len; ++i)
        result += digitsN[rand() % (digitsN.length() - 1)];

    return result;
}
