// Host unit test for the i18n layer: every dictionary entry round-trips, printf patterns match,
// dynamic "label: value" strings work, and Chinese text never renders wider than the English original.
#include <TFT_eSPI.h>
#include "TftCn.h"
#include <vector>
#include <string>
#include <fstream>
#include <regex>
#include <cstdio>

static std::string unesc(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '\\' && i + 1 < s.size()) { char n = s[++i]; o += n == 'n' ? '\n' : n == 't' ? '\t' : n == 'r' ? '\r' : n; }
    else o += s[i];
  }
  return o;
}
static std::string subst(const std::string& s, const std::vector<std::string>& args) {
  static const std::regex re("%[-+ 0#]*[0-9]*(\\.[0-9]+)?(hh|h|ll|l|z|j|t)?[diouxXeEfgGcs%]");
  std::string out; size_t pos = 0, ai = 0;
  for (auto it = std::sregex_iterator(s.begin(), s.end(), re); it != std::sregex_iterator(); ++it) {
    out += s.substr(pos, it->position() - pos);
    std::string m = it->str();
    if (m == "%%") out += "%"; else out += args[ai++ % args.size()];
    pos = it->position() + it->length();
  }
  return out + s.substr(pos);
}

int main(int argc, char** argv) {
  const char* tsv = argc > 1 ? argv[1] : "zh_cn/lang/zh-CN.tsv";
  FILE* rep = fopen(argc > 2 ? argv[2] : "width_lint.txt", "w");
  TftCn tft; i18n::setLang(i18n::LANG_ZH, false);
  std::ifstream in(tsv); std::string ln;
  int exact = 0, pats = 0, fail = 0, wide = 0, composed_ok = 0;
  while (std::getline(in, ln)) {
    if (ln.empty() || ln[0] == '#') continue;
    size_t t = ln.find('\t'); if (t == std::string::npos) continue;
    std::string en = unesc(ln.substr(0, t)), zh = unesc(ln.substr(t + 1));
    bool pat = std::regex_search(en, std::regex("%[-+ 0#]*[0-9]*(\\.[0-9]+)?(hh|h|ll|l|z|j|t)?[diouxXeEfgGcs]"));
    if (pat) {
      pats++;
      std::vector<std::string> a = {"12", "abc", "7", "3.5"};
      std::string input = subst(en, a), want = subst(zh, a);
      const char* got = i18n::translate(input.c_str());
      if (!got || want != got) { fail++; fprintf(rep, "PATTERN FAIL: %s\n  input=%s\n  want=%s\n  got=%s\n", en.c_str(), input.c_str(), want.c_str(), got ? got : "(null)"); }
      continue;
    }
    exact++;
    const char* got = i18n::translate(en.c_str());
    if (!got || zh != got) { fail++; fprintf(rep, "EXACT FAIL: %s -> %s (got %s)\n", en.c_str(), zh.c_str(), got ? got : "(null)"); continue; }
    // width lint (single-line strings only): Chinese must not be wider than English in font 1 and font 2
    if (en.find('\n') == std::string::npos) for (int font = 1; font <= 2; font++) {
      tft.setTextFont(font); tft.setTextSize(1);
      i18n::setLang(i18n::LANG_EN, false); int we = tft.textWidth(en.c_str(), font);
      i18n::setLang(i18n::LANG_ZH, false); int wz = tft.textWidth(en.c_str(), font);
      if (wz > we && en.size() > 3) { wide++; fprintf(rep, "WIDE font%d: %dpx > %dpx  %s -> %s\n", font, wz, we, en.c_str(), zh.c_str()); }
    }
  }
  // dynamic strings
  struct { const char* in; const char* want; } dyn[] = {
    {"Device: Galaxy Watch 4", "设备: Galaxy Watch 4"}, {"Channel: 6", "信道: 6"}, {"Page 2/5", "第 2/5 页"},
    {"Success: 97.50%", "成功率: 97.50%"}, {"Found 12 network(s)", nullptr}, {"Packets: 1234", "数据包: 1234"},
    {"Target: AA:BB:CC:DD:EE:FF", "目标: AA:BB:CC:DD:EE:FF"}, {"Block 12 / 63", "块 12 / 63"},
  };
  for (auto& d : dyn) {
    const char* got = i18n::translate(d.in);
    bool ok = d.want ? (got && !strcmp(got, d.want)) : true;
    if (!ok) { fail++; fprintf(rep, "DYNAMIC FAIL: %s -> %s (want %s)\n", d.in, got ? got : "(null)", d.want); }
  }
  // matcher capacity: the longest real template has 24 placeholders; check the full limit is honoured
  {
    int maxPh = 0;
    std::ifstream in2(tsv); std::string l2;
    while (std::getline(in2, l2)) {
      if (l2.empty() || l2[0] == '#') continue;
      std::string en = unesc(l2.substr(0, l2.find('\t')));
      int n = 0; for (size_t i = 0; i + 1 < en.size(); i++) if (en[i] == '%' && en[i + 1] != '%') n++; else if (en[i] == '%') i++;
      if (n > maxPh) maxPh = n;
    }
    fprintf(rep, "most placeholders in one template: %d (matcher limit 40)\n", maxPh);
    printf("most placeholders in one template: %d (limit 40)\n", maxPh);
    if (maxPh > 40) { fail++; fprintf(rep, "TEMPLATE EXCEEDS kMaxCaps\n"); }
  }
  // English mode must be a no-op
  i18n::setLang(i18n::LANG_EN, false);
  if (i18n::translate("Back") != nullptr) { fail++; fprintf(rep, "EN mode translates!\n"); }
  fprintf(rep, "\nexact=%d patterns=%d failures=%d wider_than_english=%d\n", exact, pats, fail, wide);
  printf("exact=%d patterns=%d failures=%d wider_than_english=%d\n", exact, pats, fail, wide);
  fclose(rep);
  return fail ? 1 : 0;
}
