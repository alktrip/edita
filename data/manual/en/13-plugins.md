# Plugins

Plugins add commands to Edita. They appear in the **Plugins** menu, each with its own submenu.
Edita plugins are native Mac or Linux libraries with an interface modeled on the one of
Notepad++; the Windows DLLs of Notepad++ cannot be loaded, but several Notepad++ plugins are
available ported or built from their source code.

## Plugins Admin

{{actionPluginsAdmin}} installs, updates and removes plugins. Its tabs:

| Tab | Contents |
|---|---|
| Available | Plugins that can be installed. |
| Updates | Installed plugins with a newer version. |
| Installed | The installed plugins. |
| Disabled | Plugins that are installed but not loaded. |
| Incompatible | Plugins that cannot be loaded, and why. |

Check the plugins and click **Install**, **Update**, **Remove**, **Disable** or **Enable**. The
**Find what** field searches the names and then the descriptions. The changes take effect when
Edita restarts; when closing the dialog, Edita offers to restart (it keeps the session).

Some plugins are marked **(from source)**: Edita downloads their original source code, checks
it, and builds it on your computer. This needs `cmake` and a C++ compiler, and the dialog shows
the progress. The built package is kept, so reinstalling it does not build it again.

### The Edita plugin catalog

When the dialog opens, Edita downloads the list of the [Edita plugin
catalog](https://github.com/alktrip/edita-plugins) without making you wait: meanwhile it shows
the last list it accepted (or the one that comes with Edita) and, when the new one arrives, it
updates the tabs. The version of the list is shown at the bottom right.

Before using a list, Edita checks that it is signed by the catalog and that it is not older than
the last one it accepted. Each package is checked with its SHA-256, which comes in the signed
list. Without a connection, the last accepted list is used.

The plugins of the catalog are Notepad++ plugins built from their original source
code. For now there are binaries for Linux; those for Mac are not published yet. They are installed already built, except in two cases where they are built on your
computer, like the ones marked **(from source)**: when their binaries do not work on your
computer (another architecture or another version of Qt), or when their license does not allow
distributing the binary.

| Plugin | What it does |
|---|---|
| **Reverse Lines** | Reverses the order of the lines of the selection or of the document. |
| **Simplify JSON** | Escapes, unescapes, pretty prints and minifies JSON. |
| **TidyText** | Highlights and fixes invisible characters and badly encoded text (mojibake). |
| **Auto Detect Indention** | Adapts the Tab key to the indentation of each document. |
| **SQL Column Highlighter** | In an `INSERT`, highlights the values of a column or the column of a value. |
| **Select 'N' Launch** | Opens the selection with the application associated with an extension. |
| **NppPluginOpenHost** | Opens `/etc/hosts`. |
| **XML Tools** | Checks and validates XML (with errors shown under their lines), pretty print, linearize, XPath, XSLT, closing tags automatically… Needs `libxml2` and `libxslt` (almost every distribution has them). |
| **MIME Tools** | Base64, quoted-printable and URL encoding and decoding. |
| **SelectQuotedText** | Selects the quoted text around the cursor. |
| **Indent By Fold** | Indents code by its folding, in languages without indentation rules of their own. |
| **NppStripIpAndHost** | Masks IP addresses and host names, to share logs without sensitive data. |
| **ElasticTabstops** | Elastic tabstops: aligns tab-separated columns, and converts between tabs and spaces. |
| **MZC8051** | Compiles C for 8051 microcontrollers with the MZC8051 compiler (installed separately). |
| **Datamodder SQL Formatter** | Formats SQL in several dialects (T-SQL, MySQL, PostgreSQL, Oracle…) or minifies it. |
| **NppCrossCheck** | Compares two lists and marks the items that are in one but not in the other. |
| **Pork to Sausage** | Transforms the selection with an external program and replaces it with its output. |
| **HLASM Lexer** | Highlights HLASM, the IBM mainframe assembler (`.mlc`, `.mac`, `.cpy`). |
| **OCaml Lexer** | Highlights OCaml (`.ml`, `.mli`, `.mll`, `.mly`) and, if you have `olint`, marks its warnings. |

The plugins you download for Notepad++ are Windows DLLs and cannot be loaded on Mac or Linux. A Notepad++
plugin comes to Edita when it is compiled from its source code, and then it appears in the catalog.
If you copy a DLL to the plugins folder, it shows up under **Incompatible**.

**Language plugins.** Some plugins, like HLASM Lexer and OCaml Lexer, add a language instead of
commands. They appear in the Language menu, after the languages of Edita and before **User Defined
Language**, and in the status bar picker. Files with their extensions open with that language.
Their colors are changed in the Style Configurator, like those of any language, and are saved in
the configuration file of the plugin (`~/.config/edita/plugins/config/<plugin>.xml`), so they do
not change with the theme.

The other entries of the Plugins menu open the plugins folder and show information about the
loaded plugins. The plugins you install go to `~/.config/edita/plugins/`.

{{actionImportPlugins}} (in **Settings › Import**) installs a plugin you have in a file: a `.so`
library built for your system (Mac or Linux) or a `.zip` package like those of the catalog. It is copied to the plugins
folder and loaded when Edita restarts. Windows `.dll` files do not work.

## Included plugins

| Plugin | What it does |
|---|---|
| **MarkdownViewer++** | Shows a preview of the Markdown document in a panel (Ctrl+Shift+M), with synchronized scrolling, and exports it to HTML or PDF, prints it or copies it as HTML. |
| **Python Script** | Runs Python scripts that control the editor, with the API of the PythonScript plugin of Notepad++ (`notepad`, `editor`, `console`), so many of its scripts work unchanged. It has an interactive console. |
| **Hex Editor** | Shows and edits the bytes of a file, binary files included. See below. |
| **Secret Scanner** | Underlines in red the API keys, tokens, private keys and passwords written in your files, and warns before a commit from the Git panel if the staged changes contain one. See below. |

### Hex Editor

It is Edita's own plugin, written from scratch. It does what the HEX-Editor plugin of Notepad++ does, but on the bytes of the file on disk and not on the text of the editor, which Edita keeps in UTF-8. That is why it also opens binary files and shows the real bytes of a file in another encoding.

**Plugins › Hex Editor** opens its panel with the current file (Ctrl+Alt+Shift+H, as in Notepad++). **Open File in Hex Editor…** opens any other file, even one that is not open in Edita.

- Three columns: the offset, the bytes in hexadecimal and the same bytes as ASCII (those that cannot be shown, as `·`). **Tab** switches between the bytes and the ASCII column.
- In the bytes column you type hexadecimal digits, and in the ASCII column, characters. **Insert** switches between overwrite (**OVR**) and insert (**INS**). Backspace and Delete delete. Ctrl+Z and Ctrl+Y undo and redo.
- Shift with the arrows, or the mouse, selects. Ctrl+C copies: in the bytes column as `4F 6B`, in the ASCII column as text. Ctrl+V pastes bytes written in hexadecimal, or text.
- **Go to offset** accepts `0x1F`, `1Fh` or `31`. **Find** searches for bytes in hexadecimal or for text, forwards or backwards.
- The bottom line shows the value that starts at the cursor as an 8, 16, 32 and 64-bit integer (with two numbers, little endian and big endian), as a float and as a UTF-8 character.
- **Save** writes the file. If it is open in Edita, Edita asks whether to reload it, as with any change made outside.

It opens files of up to 512 MB.

### Secret Scanner

It is Edita's own plugin; Notepad++ has nothing like it. While you type, it underlines in red what looks like a secret: GitHub, GitLab, Slack, npm and PyPI tokens; AWS, Google, OpenAI, Anthropic, Stripe, SendGrid and Azure keys; private keys (`-----BEGIN … PRIVATE KEY-----`); JWTs; passwords in URLs (`postgres://user:pass@…`); and assignments such as `password = "…"`, or any `…_SECRET=` in a `.env` file, when the value looks random. Example values (`changeme`, `${VARIABLE}`, `<your-key>`) do not count.

In **Plugins › Secret Scanner**:

- **Secrets Panel** and **Scan Current Document** show the list: line, type and the masked value (`ghp_…tB`). Double click selects the secret.
- **Scan Project** checks the Git repository of the document (what Git tracks and new files it does not ignore) or, outside Git, its folder. Double click opens the file at the secret.
- **Ignore Secret at Cursor**, or the **Ignore** button of the panel, stops reporting that value in any file. To allow a line, add the comment `edita:allow-secret`. The gitleaks (`gitleaks:allow`) and detect-secrets (`pragma: allowlist secret`) markers work too.
- **Mark Secrets While Typing** turns the underlining on or off.

Before a commit from {{actionGitCommit}}, it checks the lines being committed. If it finds something, it lists it and asks whether to commit anyway. Commits made from a terminal do not go through it.

## FTP and SFTP (from the catalog)

Edita's own plugin that does what NppFTP does in Notepad++. It is not bundled: install it from **Plugins › Plugins Admin**, in the catalog tab (**FTP and SFTP**). It uses the programs of the system: `ssh` and `sftp` (OpenSSH) for SFTP, with your `~/.ssh` configuration, keys and agent, and `curl` for FTP. Almost every distribution ships them.

**Plugins › FTP › FTP Panel** opens the panel. **Profiles…** adds the servers: name, protocol, host, port (empty: the protocol's), user, initial folder and, for SFTP, the private key.

| Protocol | What it is |
|---|---|
| **SFTP** | Files over SSH. The recommended one |
| **FTPES** | FTP encrypted with explicit TLS, on port 21 |
| **FTPS** | FTP encrypted with implicit TLS, on port 990 |
| **FTP** | Not encrypted: the password travels in the clear. Use it only on your own network |

- **Connect** opens the session and shows the initial folder. Expanding a folder in the tree lists it.
- **Passwords** are not saved to disk. For SFTP, Edita first tries your keys and agent and, if they are not enough, asks for the password or the key passphrase. For FTP it asks when connecting. They are only remembered while Edita is open.
- **New servers:** the first time you connect to an SFTP server, Edita shows its key fingerprint and asks whether to trust it. If you accept, it is saved in `~/.ssh/known_hosts`, as `ssh` does. If the key of a known server changes, Edita does not connect and explains how to remove the old one.
- **Opening:** double-clicking a file downloads it to a local copy (in `~/.cache/edita/ftp/<profile>/`) and opens it. **When you save it in Edita, it is uploaded.** If you are no longer connected, it is only saved on your computer and Edita tells you.
- **Panel buttons:** refresh, upload the current document to the selected folder, download the selected file to another folder, new folder, rename and delete. They are also in the tree's context menu. Only empty folders can be deleted.
- **Log:** every operation and error is written at the bottom.

For FTPES and FTPS, if the server uses its own certificate, turn off **Verify the server certificate** in its profile.

## Writing plugins

The plugin interface (`edita_plugin.h`) is installed with Edita (in `share/edita/plugin-sdk`),
and the source code of Edita includes a guide (`docs/plugins.md`) and an example plugin. The interface uses the
same messages as Notepad++ (`NPPM_*` and `SCI_*`), so porting a Notepad++ plugin is mostly
replacing the Windows parts.

The interface does not change during the whole 1.x series: a plugin built for Edita 1.0 works in
any 1.x without being rebuilt. New versions only add messages.
