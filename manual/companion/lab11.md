# Lab 11. Disks

> **THIS LAB:** One lesson, after Lab 7. Manual: Chapter 16. You need a Hydra with an SD card (the emulator has one),
> and the PC tool with a folder for step 7 (section 6.2).

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** Fill in step 1's table together. There are four disks, so take one each, and tell the team what you
> found. Step 3 measures the SD card's free space. While one seat measures, nobody at the other seat may save
> anything. Then swap seats, and measure again.

> **BY THE END** of this lab, you can:
>
> * list the Hydra's disks, and say what each one is good for;
> * find out how much room a file really takes;
> * check a disk for faults;
> * copy your work to the PC, and say how to get it back.
>
> **Words to know:** A **disk** is anywhere the Hydra keeps files. It can be a card, memory or ROM. A **KB**, or
> kilobyte, is 1,024 bytes. A disk's **label** is a name of its own.

### Do

1. Type `ls /dev/sd`. Each name is a disk. ✎ Fill in the table. For the details, read each disk's `ctl` file,
   like `cat /dev/sd/0/ctl`.

| Disk | What kind it is | Its size | Seen in the tree at |
|---|---|---|---|
| `0` | | | |
| `x` | | | |
| `r` | | | |
| `s` | | | |

2. Try to change the ROM disk:

```text
0:/> echo hello >/rom/test
```

   ✎ What did the Hydra say? Why can't it be done?

<div class="write l2"></div>

3. How much room does a file really take? Make a tiny file on the SD card, and watch the free space:

```text
0:/> df
0:/> echo x >/sd/0/tiny
0:/> ls -l /sd/0/tiny
0:/> df
0:/> rm /sd/0/tiny
```

   ✎ First, guess. The file holds two bytes. How much less free space will there be after you make it? Then type
   the lines. How many bytes long is the file? How much less free space was there? Why isn't that the same number?
   Section 16.5 explains it.

<div class="write l3"></div>

4. Check a disk for faults. `s` is the shared RAM disk:

```text
0:/> fsck s
```

   ✎ What did it report?

<div class="write l2"></div>

5. `du` adds up the space that files use. ✎ What does each of these say?

| I typed | It said |
|---|---|
| `du /sd/0/sample` | |
| `du /rom/bin` | |

6. A disk has a name of its own, called its label. ✎ What's your SD card's label? It's in the card's `ctl` file.

<div class="write"></div>

7. A card can be lost or broken. So make the week's copy, as in section 8.12. The PC's folder is `/pc`. Use today's
   date in place of this one, and your own name in place of `bob`. Each person copies their own directory:

```text
0:/> mkdir /pc/2026-10-12
0:/> cp -r /sd/0/bob /pc/2026-10-12
0:/> ls /pc/2026-10-12/bob
```

   In the web emulator, press **Save card** instead. ✎ Bob breaks the SD card. What do you type to get Bob's work back
   from the PC, onto a new card? What will still be missing?

<div class="write l2"></div>

### Questions

1. ✎ **Alone.** The Hydra has three kinds of disk. What are they, and what's each one good for?

<div class="write l3"></div>

2. ✎ What's a block? How many bytes is it? What's a cluster?

<div class="write l2"></div>

3. ✎ An SD card works at 3.3 volts, and the Hydra at 5. What sits between them?

<div class="write"></div>

4. ✎ **Alone.** Why does the Hydra need its own file system, HydraFS? What must be done to a new card before the Hydra
   can use it?

<div class="write l2"></div>

5. ✎ Give two ways to move a file from the Hydra to a PC (section 16.7).

<div class="write l2"></div>

> **BEFORE YOU GO:** Which of the Hydra's disks would you trust with your project? Put them in order.

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | list the disks, and say what each is | 1 |
| ☐ | say why the ROM disk can't be changed | 2 |
| ☐ | find out how much space is free, and how much a file really takes | 3 |
| ☐ | check a disk for faults | 4 |
| ☐ | find out how much a directory uses | 5 |
| ☐ | find a disk's label | 6 |
| ☐ | copy my work to the PC, and get it back | 7 |

> **CHALLENGE:** ★ The storage driver can make another RAM disk while the Hydra is running. Read the `start` and
> `stop` commands in section 16.4, and work out how. How big a disk can you make? Where does its memory come
> from? Watch `free` before and after. Don't forget to stop it.

</div>
