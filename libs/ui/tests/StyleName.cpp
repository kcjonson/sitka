// Built twice (libs/ui/CMakeLists.txt): as is, it compiles and exits 0; with SITKA_STYLE_TYPO it names
// a style that doesn't exist and must fail to compile.

#include <sitka/theme/Tokens.h>

#ifdef SITKA_STYLE_TYPO
constexpr sitka::Style kStyle = sitka::styles::pnae;
#else
constexpr sitka::Style kStyle = sitka::styles::pane;
#endif

int main() {
	return kStyle.theme.table == &sitka::tokenTable() ? 0 : 1;
}
