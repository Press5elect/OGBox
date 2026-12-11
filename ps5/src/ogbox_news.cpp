/* OGBox by Press5elect, GPL-3.0-or-later. See ogbox_news.h. */
#include "ogbox_news.h"

#include <cstring>

namespace ogbox {

std::vector<int> versionParts(const std::string &text)
{
	size_t at = (!text.empty() && (text[0] == 'v' || text[0] == 'V')) ? 1 : 0;
	std::vector<int> parts;
	int value = -1;
	for (; at < text.size(); at++) {
		const char c = text[at];
		if (c >= '0' && c <= '9') {
			if (value < 100000000) {
				value = (value < 0 ? 0 : value * 10) + (c - '0');
			}
		} else if (c == '.' && value >= 0) {
			parts.push_back(value);
			value = -1;
		} else {
			break;
		}
	}
	if (value >= 0) {
		parts.push_back(value);
	}
	return parts;
}

namespace {

std::string trimmed(const std::string &s)
{
	const size_t a = s.find_first_not_of(" \t\r");
	if (a == std::string::npos) {
		return std::string();
	}
	return s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
}

/* Markdown's marks taken out: **bold**, `code`, and a [link](address) left as its words */
std::string plain(std::string t)
{
	for (const char *mark : { "**", "`" }) {
		const size_t n = std::strlen(mark);
		for (size_t at = t.find(mark); at != std::string::npos; at = t.find(mark, at)) {
			t.erase(at, n);
		}
	}
	for (size_t open = t.find('['); open != std::string::npos; open = t.find('[', open + 1)) {
		const size_t mid = t.find("](", open);
		const size_t close = mid == std::string::npos ? std::string::npos : t.find(')', mid);
		if (close == std::string::npos) {
			break;   // (no link from here on)
		}
		if (t.find('[', open + 1) < mid) {
			continue;   // (a bracket of the text's own: the link, if any, starts at a later one)
		}
		t = t.substr(0, open) + t.substr(open + 1, mid - open - 1) + t.substr(close + 1);
	}
	return t;
}

} // namespace

News readNews(const std::string &all, const std::string &running, const std::string &after)
{
	News news;
	const std::vector<int> upTo = versionParts(running), since = versionParts(after);
	bool keep = false;
	int section = 0;
	size_t at = 0;
	while (at < all.size()) {
		size_t end = all.find('\n', at);
		if (end == std::string::npos) {
			end = all.size();
		}
		const std::string line = all.substr(at, end - at);
		at = end + 1;
		if (line.compare(0, 3, "## ") == 0) {
			/* "## 1.1.1", "## 0.0.1 (initial release)" */
			const std::string title = trimmed(line.substr(3));
			const std::vector<int> version = versionParts(title);
			keep = !version.empty() && (upTo.empty() || version <= upTo) && (since.empty() || version > since);
			section = 0;
			if (keep) {
				news.lines.push_back({ News::Kind::Version, "OGBox " + plain(title), 0 });
				news.versions.push_back(title.substr(0, title.find(' ')));
			}
			continue;
		}
		const std::string bare = trimmed(line);
		if (!keep || bare.empty() || line[0] == '#') {
			continue;
		}
		const bool indented = line[0] == ' ' || line[0] == '\t';
		if (bare.compare(0, 2, "- ") == 0) {
			news.lines.push_back({ News::Kind::Bullet, plain(trimmed(bare.substr(2))), section });
			(section == 1 ? news.added : section == 2 ? news.changed : section == 3 ? news.fixed : news.other)++;
		} else if (indented && !news.lines.empty() && news.lines.back().kind == News::Kind::Bullet) {
			news.lines.back().text += " " + plain(bare);   // a point's next line
		} else if (bare == "Added" || bare == "Changed" || bare == "Fixed") {
			section = bare == "Added" ? 1 : bare == "Changed" ? 2 : 3;
			news.lines.push_back({ News::Kind::Section, bare, section });
		} else if (!news.lines.empty() && news.lines.back().kind == News::Kind::Note) {
			news.lines.back().text += " " + plain(bare);   // a paragraph's next line
		} else {
			news.lines.push_back({ News::Kind::Note, plain(bare), 0 });
		}
	}
	return news;
}

std::string newsSummary(const News &news)
{
	std::string s;
	const auto add = [&s](int count, const char *what) {
		if (count) {
			s += (s.empty() ? "" : "  \xC2\xB7  ") + std::to_string(count) + " " + what;
		}
	};
	add(news.added, "added");
	add(news.changed, "changed");
	add(news.fixed, "fixed");
	add(news.other, news.added + news.changed + news.fixed ? "more" : "changes");
	return s;
}

} // namespace ogbox
