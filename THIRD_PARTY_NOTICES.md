# Third-party notices

| Files | Source | License |
| --- | --- | --- |
| `fonts/Inter*.ttf` | [Inter](https://github.com/rsms/inter) | [OFL-1.1](fonts/Inter-LICENSE) |
| `fonts/JetBrainsMono*.ttf` | [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) | [OFL-1.1](fonts/JetBrainsMono-LICENSE) |

## Libraries in the Windows download

`stub-windows-x64.zip` also holds DLLs of SDL, Pango, cairo, Fontconfig, GLib and
the libraries they need, unchanged, as [MSYS2](https://www.msys2.org) builds them
for its CLANG64 environment. Some of them are under the GNU LGPL. Their licences
are in the zip's `licenses` folder, and their sources and build recipes are at
[MSYS2 packages](https://packages.msys2.org). Each DLL can be replaced with
another build of the same library.
