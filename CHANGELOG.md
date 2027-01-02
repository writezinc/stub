# Changelog

What is new in Stub, newest first. The numbers before 0.9 were given afterwards and have no downloads.

## 0.9: At home on a PC

**New**
- Stub runs on Windows. It lists files and folders itself there, and new versions are downloaded from the releases page
- Stub has its own repository now, and looks for updates there
- Pictures, files and folders are chosen in the file window of your desktop. "Choose a picture" opens it at once, and
  the settings stay open to show how the picture looks
- The window has round corners. It is square where it fills the screen, and on desktops that cannot mix windows

**Better**
- Settings fit in one window without scrolling: Look, Writing and Stub at the left, what they hold at the right
- Saving is a small form with Cancel and Save
- The shortcuts stand in two columns
- Titles and the button that closes stay in place in a small window, and the rest fades out where it goes on
- Selected and found words have round corners too

## 0.8: Your files stay yours

**Files**
- Ctrl S writes only what you changed. All else in the file stays byte for byte: its signs, empty lines, HTML,
  spaces, and lines that end as on Windows
- Nearly every Markdown and text file can be written back now. Before, Stub asked for a name for most of them
- Stub reads the file again before it writes it, and asks for a name when something would be lost
- One changed cell changes one line of a table, and columns keep their width and side
- `_slanted_`, `__bold__` and headings with a line of `===` or `---` under them are shown as such

**Fixed**
- Saving a file that only you may read let others read it
- Saving through a link put a new file in place of the link

## 0.7: Nothing gets lost

**New**
- `Code` in a line: between two `` ` ``, with Ctrl E, or from the bar over selected words
- Ctrl F looks in this note first, and F3 and Shift F3 go to the next and the last place
- Ctrl H replaces
- F1 shows the shortcuts
- Code says what it is written in, after ```` ```sh ````
- `3.` begins a list at 3
- Links to a file beside the note open it here, and links to a heading go there

**Files**
- Far more Markdown files stay as they are when Ctrl S writes them back: links to other files, the language of code,
  numbers of lists, `*` and `+` for items, small headings, and what stands between `---` at the top
- Signs like `*` and `#` that are only signs stay signs in a file

**Fixed**
- Text typed on a divider could not be seen
- `---` in front of words deleted them
- Backspace did nothing on a divider
- Words with several looks at once, empty rows and code with `` ` `` in it changed in Markdown files
- Rows copied out of a table made a crooked table
- Bold and links got into code
- Enter after Ctrl F could make a new note instead of going to the word

## 0.6: Lighter

**New**
- Stub lives in the Zinc repository now, in `examples/stub`, and looks for updates there

**Lighter**
- About half the memory: 4.5 MB instead of 12 for a short note, and 6.4 instead of 18 for one with 16,600 words,
  beside the window and the libraries
- Half the program: 380 KB instead of 750
- Scrolling a long note takes about a fifth of the work

**Fixed**
- Stub did not open on desktops where it ran on Wayland directly

## 0.5: Small things that were missing

**New**
- `**bold**`, `*italic*`, `~~crossed out~~`, `==marked==` and `[links](address)` turn into what they mean while you
  type. Undo brings the signs back
- Lists in lists: Tab moves a line in, Shift Tab moves it out
- Alt with the arrows moves lines, Ctrl Enter ticks a to-do
- Ctrl B and Ctrl I work before you type, and there are keys to cross out and to mark
- The count says how many words are selected
- Open the last closed note, go to a note by its number, text size, full screen, and paste only the words
- *Save every note as files* puts a Markdown copy of everything in a new folder
- `stub --new` opens an empty note from anywhere

**Files**
- Ctrl S writes an opened file back when nothing else in it would change, and asks for a name when something would
- Stub asks before it writes over a file that another program changed
- Files in UTF-16 open

**Fixed**
- The second Ctrl S could lose the name of the file
- A PDF took the place of the file that the note belongs to
- WebP pictures were missing from the list of files
- Large text files opened slowly
- Input methods for Korean, Japanese and others could end Stub on computers without a UTF-8 language

## 0.4: The first app

- Stub as a program for Linux, made with Zinc and RVE after the design in LucidPad: the page, the pencil that goes
  back in time, tabs, search, links, tables, spelling, backgrounds, files, PDF and updates, in English, Mongolian and
  Japanese
