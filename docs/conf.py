from pathlib import Path
import re

from pygments.lexers import GasLexer, TextLexer
from sphinx.highlighting import lexers

main_h = Path(__file__).resolve().parent.parent / 'src' / 'main.h'
match = re.search(r'#define\s+APP_VER\s+"([^"]+)"', main_h.read_text())
version = match.group(1) if match else '3.0.0'
release = version

project = 'ForceCommand'
extensions = ['myst_parser']
myst_heading_anchors = 4
source_suffix = {
    '.md': 'markdown',
}
root_doc = 'index'
exclude_patterns = ['_build', 'requirements.txt', 'conf.py']
html_theme = 'furo'
html_theme_options = {
    'top_of_page_buttons': [],
}
html_title = 'ForceCommand v' + version
html_static_path = ['_static']
html_css_files = ['custom.css']
html_show_sourcelink = False
html_copy_source = False

# Map documentation code-fence languages that Pygments does not ship with.
# Use custom lexer entries so TMS9900 '>' immediates are not treated as fatal
# lexing errors; custom.css renders those error tokens as normal code.
lexers['asm'] = GasLexer(stripnl=False)
lexers['tms9900'] = GasLexer(stripnl=False)
lexers['ld'] = TextLexer(stripnl=False)
