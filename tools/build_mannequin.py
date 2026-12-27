"""Build the self-contained C++ mannequin inspector."""
import base64, os, pathlib, subprocess

def compile_editor(root, out):
    wasm = out / 'mannequin.wasm'
    exports = 'equipment clothing graphics panels body_count face build index_count indices skeleton duration pose'.split()
    subprocess.run([os.environ.get('CXX_WASM', 'clang++'), '--target=wasm32',
                    '-std=c++23','-O2','-nostdlib','-ffreestanding','-mbulk-memory',
                    '-fno-exceptions','-fno-rtti','-I'+str(root/'src'),
                    str(root/'src/platform/mannequin_wasm.cpp'),'-Wl,--no-entry',
                    '-Wl,-z,stack-size=1048576', *['-Wl,--export='+e for e in exports],
                    '-o',str(wasm)], check=True)
    page = (root/'web/mannequin.html').read_text(encoding='utf-8')
    page = page.replace('__WASM__',base64.b64encode(wasm.read_bytes()).decode())
    (out/'mannequin.html').write_text(page,encoding='utf-8')
    return base64.b64encode(page.encode()).decode()

if __name__ == '__main__':
    root = pathlib.Path(__file__).resolve().parents[1]
    (root/'dist').mkdir(exist_ok=True)
    compile_editor(root,root/'dist')
