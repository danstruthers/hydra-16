# Lab 7. The Tree of Files

> **THIS LAB:** One lesson, after Lab 3. Manual: Chapter 11. You need a Hydra at its `0:/>` prompt.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** You can both `cd` where you like, because each seat has a place of its own
> in the tree. Steps 6 and 7 need both seats at once, so wait for each other before you start step 6.

> **BY THE END** of this lab, you can:
>
> * move around the Hydra's tree of files, and say where you are;
> * read a device through its file;
> * make a directory appear in a second place, and take it away again.
>
> **Words to know:** The **tree** is the Hydra's one set of names for every disk and device, with `/` at the top.
> A **path** is the way to a file, from directory to directory, like `/rom/lib/forth`. `..` means the directory above
> the one you're in.

### Do

1. Walk around the tree. First, guess where each line will take you. Then type it, and write where you really
   are. The prompt tells you, and so does `pwd`.

| I typed | My guess | Where I am now |
|---|---|---|
| `cd /rom/lib/forth` | | |
| `cd ..` | | |
| `cd ../songs` | | |
| `cd /` | | |

2. ✎ Draw the part of the tree you just walked through: `/`, `rom`, `lib`, `forth` and `songs`.

<div class="space s2"></div>

3. Type `ls -l /rom`. ✎ How can you tell a directory from a file in a long listing? Which is the biggest file there?

<div class="write l2"></div>

4. Type `df`, and fill in the table.

| Disk | Where it appears | Its size | How much is free |
|---|---|---|---|
| | | | |
| | | | |
| | | | |
| | | | |

5. Devices look like files. ✎ What does each of these show?

| I typed | It showed |
|---|---|
| `cat /dev/time` | |
| `cat /dev/ticks` | |
| `ls /dev`, and count the names | |

6. `bind` makes one directory appear in another place. Try it, and undo it:

```text
0:/> ls /mnt
0:/> bind /rom/songs /mnt
0:/> ls /mnt
0:/> unmount /mnt
0:/> ls /mnt
```

   ✎ What was in `/mnt` before, during and after? Were any files copied? While yours showed the songs, what did
   `ls /mnt` show at the other seat?

<div class="write l2"></div>

7. Type `ns`. It prints the recipe that built your whole tree. ✎ Copy the lines that end in `/bin`. How many
   directories is `/bin` made of? Then compare your first line with the other seat's. What's different, and what does
   that tell you about `/ram`?

<div class="write l4"></div>

### Questions

1. ✎ **Alone.** What's a path? What's the difference between `/ram/notes` and `notes`?

<div class="write l2"></div>

2. ✎ What do `.` and `..` mean?

<div class="write"></div>

3. ✎ The Hydra has several disks, but only one tree. Which directory is each disk seen at?

<div class="write l2"></div>

4. ✎ `/bin` is a **union**, which means several directories seen as one. Name two of them. If two of them have a program with
   the same name, which one runs?

<div class="write l2"></div>

5. ✎ **Alone.** Each task has a **namespace** of its own. Use that to explain what you saw at the two seats in step 6.
   With only one seat, try the experiment in section 11.5 instead.

<div class="write l2"></div>

> **BEFORE YOU GO:** Is `/dev/time` a file? Why do you think so?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | move around the tree with `cd`, with full paths and with `..` | 1 |
| ☐ | draw part of the tree | 2 |
| ☐ | read a long listing, and tell a directory from a file | 3 |
| ☐ | say how big each disk is, and how full | 4 |
| ☐ | read a device through its file | 5 |
| ☐ | bind one directory onto another, and take it away again | 6 |
| ☐ | find out with `ns` which directories make `/bin` | 7 |

> **CHALLENGE:** ★ Make a directory `/ram/mybin`, and put a script in it. Then bind it *after* `/bin` with
> `bind -a /ram/mybin /bin`. Can you now run the script by its name alone? Use `ns` to see your change, and
> explain what `-a` did. What would `-b` have done?

</div>
