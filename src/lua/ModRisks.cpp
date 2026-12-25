#include "Mods.h"
#include <algorithm>
#include <map>
#include <set>

namespace
{
	struct Token
	{
		enum Type
		{
			name,
			string,
			other,
		};
		Type type;
		ByteString text;
	};

	bool IsNameChar(char ch)
	{
		return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_';
	}

	// The length of [[ or [==[ at this position, 0 if there is none.
	size_t LongBracket(const ByteString &source, size_t pos)
	{
		if (pos >= source.size() || source[pos] != '[')
		{
			return 0;
		}
		auto end = pos + 1;
		while (end < source.size() && source[end] == '=')
		{
			end += 1;
		}
		return end < source.size() && source[end] == '[' ? end + 1 - pos : 0;
	}

	std::vector<Token> Tokenize(const ByteString &source)
	{
		std::vector<Token> tokens;
		size_t pos = 0;
		auto skipLong = [&source, &pos](size_t open) {
			auto close = "]" + ByteString(open - 2, '=') + "]";
			auto begin = pos + open;
			auto end = source.find(close, begin);
			pos = end == source.npos ? source.size() : end + close.size();
			return ByteString(source.substr(begin, (end == source.npos ? source.size() : end) - begin));
		};
		while (pos < source.size())
		{
			auto ch = source[pos];
			if (source.compare(pos, 2, "--") == 0)
			{
				pos += 2;
				if (auto open = LongBracket(source, pos))
				{
					skipLong(open);
				}
				else
				{
					pos = std::min(source.find('\n', pos), source.size());
				}
			}
			else if (auto open = LongBracket(source, pos))
			{
				tokens.push_back({ Token::string, skipLong(open) });
			}
			else if (ch == '"' || ch == '\'')
			{
				auto begin = ++pos;
				while (pos < source.size() && source[pos] != ch && source[pos] != '\n')
				{
					pos += source[pos] == '\\' ? 2 : 1;
				}
				pos = std::min(pos, source.size());
				tokens.push_back({ Token::string, ByteString(source.substr(begin, pos - begin)) });
				pos += 1;
			}
			else if (IsNameChar(ch))
			{
				auto begin = pos;
				while (pos < source.size() && IsNameChar(source[pos]))
				{
					pos += 1;
				}
				tokens.push_back({ Token::name, ByteString(source.substr(begin, pos - begin)) });
			}
			else
			{
				if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
				{
					tokens.push_back({ Token::other, ByteString(1, ch) });
				}
				pos += 1;
			}
		}
		return tokens;
	}

	struct Module
	{
		String reason; // for everything that is not listed; nothing if that is harmless
		std::set<ByteString> harmless;
		std::map<ByteString, String> reasons;
	};

	const String runsPrograms = "can run other programs";
	const String files        = "can read and change your files";
	const String deletesFiles = "can delete or move your files";
	const String internet     = "can send and receive data over the internet";
	const String runsCode     = "runs code that this check cannot see";
	const String hides        = "can hide what it calls from this check";

	const Module fileSystem = { files, { "list", "exists", "isFile", "isDirectory", "isLink", "makeDirectory" }, {
		{ "removeFile"     , deletesFiles },
		{ "removeDirectory", deletesFiles },
		{ "move"           , deletesFiles },
	} };
	const Module platform = { "", {}, {
		{ "openLink"      , "can open web pages" },
		{ "clipboardPaste", "can read your clipboard" },
	} };
	const Module simulation = { "", {}, {
		{ "deleteStamp", "can delete your stamps" },
	} };

	const std::map<ByteString, Module> modules = {
		{ "os", { runsPrograms, { "time", "clock", "date", "difftime", "exit", "getenv", "setlocale", "tmpname" }, {
			{ "remove", deletesFiles },
			{ "rename", deletesFiles },
		} } },
		{ "io", { files, { "write", "stdout", "stderr", "type" }, {
			{ "popen", runsPrograms },
		} } },
		{ "fs"        , fileSystem },
		{ "fileSystem", fileSystem },
		{ "http", { internet, {}, {
			{ "getAuthToken", "can ask for access to your account" },
		} } },
		{ "socket"    , { internet, { "gettime", "sleep" }, {} } },
		{ "package"   , { "can run any program code", {}, {} } },
		{ "ffi"       , { "can run any program code", {}, {} } },
		{ "debug"     , { hides, { "traceback", "getinfo" }, {} } },
		{ "platform"  , platform },
		{ "plat"      , platform },
		{ "sim"       , simulation },
		{ "simulation", simulation },
		{ "tpt", { "", {}, {
			{ "getscript"    , "downloads and runs another script" },
			{ "get_clipboard", "can read your clipboard" },
		} } },
	};

	const std::map<ByteString, String> functions = {
		{ "load"      , runsCode },
		{ "loadstring", runsCode },
		{ "loadfile"  , runsCode },
		{ "dofile"    , runsCode },
		{ "getfenv"   , hides },
		{ "setfenv"   , hides },
	};
}

std::vector<ModRisk> FindModRisks(const ByteString &source)
{
	std::vector<ModRisk> risks;
	auto add = [&risks](ByteString call, String reason) {
		if (std::none_of(risks.begin(), risks.end(), [&call](auto &risk) { return risk.call == call; }))
		{
			risks.push_back({ call, reason });
		}
	};
	if (source.BeginsWith("\x1b"))
	{
		add("compiled code", "cannot be checked at all");
		return risks;
	}
	auto tokens = Tokenize(source);
	auto is = [&tokens](size_t i, const char *text) {
		return i < tokens.size() && tokens[i].type == Token::other && tokens[i].text == text;
	};
	auto isName = [&tokens](size_t i) {
		return i < tokens.size() && tokens[i].type == Token::name;
	};
	for (size_t i = 0; i < tokens.size(); i++)
	{
		if (!isName(i))
		{
			continue;
		}
		auto &name = tokens[i].text;
		auto isField = i >= 1 && (is(i - 1, ".") || is(i - 1, ":")) && !(i >= 2 && is(i - 2, ".")); // x.os, but not x..os
		if (isField && !(i >= 2 && tokens[i - 2].text == "_G"))
		{
			continue;
		}
		if (is(i + 1, "=") && !is(i + 2, "="))
		{
			continue; // a variable or field of the script that has the same name
		}
		if (name == "_G")
		{
			if (!(is(i + 1, ".") && isName(i + 2)))
			{
				add("_G", hides);
			}
		}
		else if (name == "require")
		{
			auto argument = is(i + 1, "(") ? i + 2 : i + 1;
			if (argument >= tokens.size() || tokens[argument].type != Token::string)
			{
				add("require", runsCode);
			}
			else if (auto it = modules.find(tokens[argument].text); it != modules.end() && it->second.reason.size())
			{
				add("require " + it->first, it->second.reason);
			}
		}
		else if (auto function = functions.find(name); function != functions.end())
		{
			add(name, function->second);
		}
		else if (auto it = modules.find(name); it != modules.end())
		{
			auto &module = it->second;
			if ((is(i + 1, ".") || is(i + 1, ":")) && isName(i + 2))
			{
				auto &member = tokens[i + 2].text;
				auto reason = module.reasons.find(member);
				if (reason != module.reasons.end())
				{
					add(name + "." + member, reason->second);
				}
				else if (module.reason.size() && !module.harmless.count(member))
				{
					add(name + "." + member, module.reason);
				}
			}
			else if (module.reason.size())
			{
				add(name, module.reason);
			}
		}
	}
	return risks;
}
