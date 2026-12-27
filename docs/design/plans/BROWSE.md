## **Browsing a host's folders in `surf` and `textsurf`**

Built in December 2026, all six steps, on the Hydra and in danlang.  It carries on from [GRID.md](GRID.md).  How to use it is in
[the grid](../../10-grid.md#a-hosts-folders).  It's been shown in the emulator, on both boards' timing, and with danlang's browsers on
the PC; not yet on a board.

The user's request: attach to a remote system with a `grid!` SURF and go through its folders as a web browser goes through an
FTP site, with 9P alone.  The host publishes what its settings say.  A page opened from a folder is shown as any page is, and
a picture as a linked one is.  Later, what's there will depend on who asks: the host will know its readers, or their systems,
and give each what they're allowed.

**In short:**

* 9P has folders, so nothing new goes over the wire.  A listing is a folder's own entries, and the browser draws it.
* Every folder has a view of its files, `grid!host/docs/.`, also one with an `index.idml`.  `u` goes up to it.
* A listing has each file's size and date, and a way up.
* A PC publishes with a new program, `gridhost.js`, and a file of `bind` lines, the Hydra's way of making a tree.
* `allow` lines say who may do what.  For now the only reader is `anyone`.

### **What there was before**

| | Before | Missing |
| :-- | :-- | :-- |
| A folder with no `index.idml` | A list of links, names only | Sizes, dates, a way up |
| A folder with one | The page | Any way to see the files |
| A page (`.idml`) or a text from a list | Shown as from the command line | |
| A picture (`.bmx`) from a list | `surf` shows it, till a key | `textsurf` says it can't be shown |
| Any other file | "it isn't a text, and can't be shown" | A way to keep a copy |
| A PC as a host | danlang's `grid-site`, a folder and a list of what may be written; the tour's `host.js` | A program that publishes several places, from a file |
| The Hydra as a host | `exportfs -r DIR`: one tree, and anyone may write in it | A tree of its own for readers, that can't be changed |

### **A folder's files**

`grid!mars/docs/` is a folder's page, as before: its `index.idml`, or its files when it has none.  `grid!mars/docs/.` is always its
files.  `.` is the folder itself, as in any path, so a page can link to its own files with `~link(surf: .){All the files}`.
A SURF's last `.` used to be dropped; that's the one thing that changed for pages there were.

The new key is `u`, up.  From a page, a text or a picture it goes to the files of the folder it's in, and from those to the
folder above.  At the host's top it says so.  `b` goes back through all of it, as each view has a SURF of its own.

```
grid!mars/docs/.

mars/docs
=========

../
old/                                        2026-11-02
club.idml                            4,102  2026-12-20
flag.bmx                             3,880  2026-12-24
rules.txt                              912  2026-10-31
```

* A folder in a listing opens as its files too (`old/.`), so browsing stays browsing.  Its page is there to open: `index.idml`.
* The order is the host's: a host on the PC gives folders first, then names in order.
* A name over 31 characters is a short one here (`a-document-whose-nam~400B4F.txt`), as everywhere on `/grid`.  It opens the file.
* A link in the list is `./NAME`, since a name may have a `!` in it.  One with a `#` can't be linked to, and danlang shows its name alone.
* The name has 32 columns, fewer on a narrow screen (17 at least).  A longer one has a line to itself, with its size and date on the next.
* **A page's program** still gets a plain list from `(grid :select "notes/")`, a link for each name and nothing more, so that
  the programs there are go on working.  `"notes/."` gives it that list though there's an `index.idml`.

### **What opening a file does**

By the end of its name, as before:

| | `surf` | `textsurf` |
| :-- | :-- | :-- |
| `.idml` | The page | The page |
| A text (`.txt`, `.md`, `.hl` ...) | The text | The text |
| `.bmx` | The picture, alone, till a key | Its size, and that `surf` shows it |
| Anything else | A copy is offered | A copy is offered |

`s` keeps a copy of what's chosen, or of the page shown, in a file: it asks for the name, and asks again before it writes over
one that's there.  Only its reader can do this.  A page can't, nor can its code.

* What couldn't be shown stays the one that `s` keeps till another key, whatever is chosen.
* `Keep as: ` has the file's own name filled in.
* From a script it's `s FILE`, or `s N FILE` for the Nth thing's link.  There's nobody to ask, so it never writes over a file.
* A form's answer can't be kept: asking for it again would send the form again.  (danlang still has its text, and keeps that.)

### **Being a host: `gridhost.js`**

```
node reborn/sim/tools/gridhost.js workshop.txt
```

```
# workshop.txt: what this PC shows on the grid
listen localhost                        # this PC's own programs alone; 0.0.0.0 lets other computers in
bind C:/source/club        /            # its index.idml is the host's front page
bind C:/photos/hydra       /pictures
bind C:/docs/rules.txt     /rules.txt   # a file by itself
bind C:/share/in           /in
allow anyone write /in                  # everything else can only be read
```

* **`bind new old`** is the Hydra's own (`/rom/lib/namespace`, rc), so the file says the same thing in the same words: this, there.
  What isn't bound isn't there.  The folders on the way to `old` are made, and hold only what's bound in them.
* **`allow who right path`** gives `read`, `write` or `nothing` from a path down; the longest path that fits is the one that counts.
  With no such line, anyone may read all that's bound, and nobody may write.
* **What a reader may not read isn't listed**, and asked for by name it's `not found`, so nobody learns that it's there.
* **It keeps to what's bound**: no `..` past it, no links or junctions out of it, none of Windows's other names for a file (`a:b`,
  `nul`, `a.`), and no names that start with a dot.
* A mistake in the file stops it from starting, with the line's number.  It never serves with half its settings.
* Many readers at once (200), and files read as they are at that moment.
* Decided while it was built: a path in `allow` fits in either case, as Windows's names do; the settings file is never shown, though it
  be in a folder that's bound; a write can't start more than 1 MB past a file's end, or one message could fill the disk; a file's
  mode can't be changed; and what's bound, the folders on the way to it, and one with a stricter `allow` in it, can't be moved or removed.

**On the Hydra**, `exportfs -n FILE` takes the same lines but `listen` (32 of them, 2,048 bytes).  It makes the tree in a namespace of its own, so the binds are real ones,
and serves that.  `exportfs` as it is stays, for the PC that mounts the Hydra as its own user.

`exportfs` had a fault, mended first: **`-r DIR` could be got out of.**  A name from the client was compared with `.` and
`..`, and then added to the path as it came.  So one name that held a `/`, as `../../sd/0`, went above the root, in a walk, an
attach or a create.  No 9P client of ours sends one, but a hostile one could.  9P has no `/` in a name, so such a name is refused
now, and a `..` in an attach's path stops at the root.

### **Who's asking: later, but allowed for**

Logging in isn't built in this plan.  These are the choices that let it come later without changing the browsers or the pages:

* **A reader's tree is made as they attach**, by who they are, and everything else asks that tree.  Today it's `anyone`'s for all.
* **`allow` has its `who` from the start.**  A name other than `anyone` is a mistake until there's a way to prove it, so nobody
  can write `allow ann read /private` and believe that it does something.
* **A name isn't proof.**  9P's attach carries a user's name, and anyone can send any name, so the host doesn't look at it.
* **9P has the place for it**: `Tauth` opens a file for a conversation before the attach.  The proof can be a key both ends have,
  used as `seal` uses one (HMAC-SHA-256 of what the host sends, so the key itself never crosses).  The key could be a
  person's or a system's: both are a `who`.
* **`/grid` keeps one connection a host.**  Then it will keep one for each host and `who`.
* **9P isn't encrypted.**  Logging in decides who may ask; it doesn't stop someone on the network between from reading the
  answers.

### **Costs**

Measured before it was built, in the emulator, at 115200 baud, with a folder of 100 files on a host:

| 100 files | 1.8D | 2.0A |
| :-- | --: | --: |
| The old list, from the command to its last line | 8 s | 3 s |
| Laid out and printed alone, from `/ram`: a list of names | 4 s | |
| ... names, sizes and dates in fixed columns (a `~pre` with links) | 5 s | |
| ... the same as a `~table` | 8 s | |

So a listing is a `~pre` with links in it, a second more than now on a 1.8D for 100 files.

Room, as the build counts it: `textsurf` has 990 bytes free in its first ROM bank and 8,757 in its second (1,472 and 10,473 before),
`surf` 207 and 331 (41 and 1,637).  **`surf` has no room for more** without a third bank.  The ROM disk has 6 blocks of 1K free of 1,664.

### **Steps**

Each had its tests first, and all are built.

1. The files view: `/.`, `u`, and a listing with sizes and dates, in `textsurf` and `surf`.
2. `gridhost.js`: `bind`, `allow`, and what it must refuse.
3. Opening: what `textsurf` says of a picture, and `s` in both.
4. `exportfs`: its root kept to, then `-n`.
5. danlang's `textsurf` and `surf`, the same as 1 and 3.
6. The books: [the grid](../../10-grid.md), the manual's Chapter 26, and the Technical Reference.

Their tests: `textsurf-files`, `textsurf-keep`, `textsurf-keep-keys`, `surf-files`, `gridhost`, `9p-root`, `9p-raw`, `9p-publish`,
`9p-tree`, `9p-settings`; `reborn/tests/gridhostcheck.js`, the host with no emulator; and danlang's `tests/grid`.

### **Left**

* Logging in, as above.
* On the Hydra a long settings file can meet `namespace full`: all tasks have 64 mount points' names between them.
* A bind over a file of `/pc` doesn't hide the same name in the other case, since Windows takes both for one.
