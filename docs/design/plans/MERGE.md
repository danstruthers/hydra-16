## **Merging the game's branch, `reborn-commands`**

**Done on 27 December 2026**, by the steps below, with `reborn-commands` at 8877ed33: four commits more than was
rehearsed (the Vera X's window scrolled by the card), and so one test more.  Git stopped at the same files, and all 771
tests passed on both boards.  `reborn` went into `main` the same day.  Of [Part 7](#after), the books' examples have been
run again and put right; the ROM disk's `README` waits for the next change to the ROMs, and the rest is
[REVIEW.md](REVIEW.md#steps)'s steps.  The rest of this page is the plan as it was approved.

*A plan, for your yes* (26 December 2026).  Nothing in it has been done to either branch: no merge, no push.  It was
rehearsed from start to finish in throwaway folders, with the review's faults mended and `reborn` as it is on GitHub
today (4f9df420; `reborn-commands` at 907bde5f).  Once the merge is in, this page can go.

---

### **In short**

* **Two merges, one after the other, into `reborn`:** first the review's fixes (this branch, 9 commits), then
  `reborn-commands` (1,458 commits).  Then `reborn` into `main`, as usual.
* **Git stops at 4 files in the first and 34 in the second.**  Half of them are ROM images and PDFs.  The rest are
  settled by small scripts, which made the files that were tested, from a clean start: so the real merge repeats this
  one.
* **Six things broke without Git saying a word** ([Part 4](#quiet)).  All are dealt with.  The one
  that matters: **the merged system is 12 KB too big for its three ROM chips**, as the game has the fourth socket.  The
  cure is ready, and was in the tests.
* **The merged system builds, and all 770 tests pass on both boards**, the game's 462 among them.  Nothing has been
  tried on a real board.
* **Nothing stands in its way.**  The game's session pushed its latest work this evening, and that's in what was tested.

---

### **1. Before it starts**

| | What | Why |
| --: | :-- | :-- |
| 1 | Is all the game's work on GitHub? | What isn't there isn't merged.  It was at the time of writing: nothing uncommitted in its folder |
| 2 | No one pushes to `reborn` or `reborn-commands` till it's done | An hour or two.  If either has moved, the scripts are run again on the new heads; they stop with a message if something isn't as they expect |
| 3 | The two heads are written down (a local tag for each) | To go back to |

---

### **2. The steps**

All in one new temporary worktree under `F:\.claude\hydra-2\wt`; your main folder and the other sessions' aren't
touched.  The scripts are in `F:\.claude\hydra-2\review\merge`.

1. **The fixes into `reborn`.**  `git merge` of this branch; `resolve-reborn.js` settles `exportfs.s`; build; commit
   with the images.
2. **`reborn-commands` into that.**  `git merge --no-commit`; `resolve.js` (the code and the books), `hunks.js` (the
   tests), `bare.js` (the ROM's room), `tests-after.js` (one test); build; commit with the images.
3. **The checks** ([Part 5](#checks)), before anything is pushed.
4. **Push `reborn`**, on your word.  GitHub then runs the whole suite on both boards on a machine of its own, some 70
   minutes.  With the old system's tests mended, it should be green for the first time since 18 December.
5. **`reborn` into `main`**, on your word, and pushed.
6. **The game's session goes on from `reborn`**: it merges `reborn` into its own branch, which is then only a
   fast-forward.  `reborn-commands` isn't used after that.

---

### **3. Where Git stops, and what's done**

**In the first merge:** `prom0.bin` to `prom2.bin` (built again), and `exportfs.s`, where both sides changed how a file
is closed: `reborn`'s order, and then the fixes' look at CLOSE's error.

**In the second:**

| Files | What's done |
| :-- | :-- |
| `reborn/tests/tests.js` | The branch split it into 26 files.  `reborn`'s 22 changes since are each put in the file that now has their lines; the review's three suites are added to the list |
| `reborn/tests/areas.js`, `reborn/sim/test.js` | The branch's |
| `base/sim/test.js` | The branch's, and the fix that lets a system of your own run its tests |
| `reborn/sim/web.js`, `web/page.js` | Both sides' |
| The books' text: `08-shells`, `app-h-emulator`, `t11-lab-answers-1`, `r2-commands` | The branch's wording, with the new facts in it (`bind` and its three fellows are programs; `gridhost.js`) |
| The books' screens: `00-preface`, `09-files`, `11-commands`, `17-other`, `t12-lab-answers-2`, `forth-own-devices`, `r4-forth` | `reborn`'s, till the books' examples are run again ([Part 7](#after)) |
| Four PDFs, and the web page | `reborn`'s: they wait for a release, as you decided |
| Twelve images: the BIOS's eight, `prom0.bin` to `prom2.bin`, `sdcard.img` | Built again |

---

<a id="quiet"></a>
### **4. What breaks without Git saying so**

The rehearsal found these.  Each is mended on this branch already, or in the scripts.

* **The ROM is full.**  The game's chip takes the fourth socket (U36), so HydraOS has three: 96 banks of 16 KB.  With
  the new browsing, the four new programs and the game branch's own growth, it needs 97.  **The cure:** three files of
  source on the ROM disk that `as` reads (`toollib.s`, `srvlib.s`, `nslib.s`) go there without the comments *inside*
  their code.  Their headers, which say how each routine is called, stay; so do all comments in the repository.  Four
  programs assembled both ways came out byte for byte the same.  That leaves 93 of 96 banks used, 17 KB of it free on
  the ROM disk.  The review had this down for the new utilities ([REVIEW.md](REVIEW.md), 4.4), which will need the
  rest of `/lib/as` done the same way.
* **surf wouldn't build.**  The fixes left a date routine out of its library to make room, and the new folder view uses
  it.  It's back, on this branch.
* **Four of `reborn`'s new tests lost their helpers** when they moved into the branch's split files: a path a folder
  deeper, and two shared functions.  `names.js` looks for any others, and finds none of ours.
* **The C library's test ran out of memory.**  Its code has grown on both sides, and its 4000 bytes of heap no longer
  fitted.  It asks for 3000 now, on this branch.
* **A sound test was too quick.**  `fmstraight` swaps the speakers while the note before is still dying away, and the
  merged system's timing shows it.  It waits a second longer.
* **A game test knew two right answers and got a third.**  In `dq0answer`, on the 2.0A at the fastest pace, a rat stood
  in the way, so the character was still beside the bones: "You reach for the bones".  In good time, so it counts now.

**Tight places in the merged system:** page 1 of the BIOS has 65 bytes free (the build warns under 128), page 0 has 428;
surf's second bank 331, kdev 391, asm 788.  None of them stops the merge.

---

<a id="checks"></a>
### **5. The checks, before anything is pushed**

| Check | In the rehearsal |
| :-- | :-- |
| It builds; a build from nothing gives the same images | Yes.  This branch's own images, built from nothing, are Git's as well |
| No test is lost or doubled | 736 tests, and the base's 34: `reborn`'s, the review's and the branch's are all there, none twice |
| HydraOS's own 274 tests, and the base's 34 | All pass, on both boards |
| The game's 462 tests | All pass, on both boards |
| `web.js --check`, `callref.js --check`, the tests' own map (`areas.js`) | All good |
| On your board | Not done.  `hwtest`, a card, the serial port, surf and a game: worth ten minutes before `main` |

**How long:** the merges and the build took a quarter of an hour, and the whole suite, both boards at once, 44 minutes.
So about an hour, most of it waiting; more if another session's tests are running.

---

### **6. If it goes wrong**

* **Before the push:** the temporary worktree is thrown away, and nothing has happened.
* **After it:** `git revert -m 1` of the merge's commit undoes it without rewriting anyone's history.  A second try
  later then has to undo that revert first.  Going back to the tag is simpler, if no one has pulled.

---

<a id="after"></a>
### **7. After it**

1. **The books' examples run again** against the merged system, and the screens that changed put right: free space, task
   counts, call counts, bank numbers, a figure of `/bin`.  PDFs at the next release.
2. **`reborn/romfs/README`** counts its programs: four more.
3. Then the review's next steps, in the order you chose: the folders (`hydra-os/`, `games/`, the disk into `base/`),
   work on `main`, then `round`, the speed changes, and the utilities.

---

### **8. What I need from you**

* A yes to this plan, or what to change in it.
* That no other session pushes to `reborn` or `reborn-commands` while it's done.
