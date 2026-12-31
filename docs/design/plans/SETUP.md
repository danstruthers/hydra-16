## **setup: a menu for the Hydra's settings**

*A plan* (30 December 2026), approved and built the same day: steps 1 to 4 of section 7.  Step 5, on the board, isn't done.  Sizes
and times are measured, in the emulator.

**In short:**

* **`setup` is one screen with the settings people change**: the clock, the shell, the characters' size, the colours, the
  volume, the serial port's speed.  Each change is seen, or heard, at once.
* **They're kept on the card**, in a short file you can read and edit.  The Hydra runs it at each boot.
* **You can always get back.**  A setting that could leave you with nothing to read undoes itself, and an `S` held down
  through the reset starts the Hydra without the file.
* **Two small changes to the system** are needed: `init` runs the file, and the video driver keeps the colours and the font
  chosen after a game has had the screen.

---

### **1. What's wrong today**

Almost everything can be set already, but each setting has its own place and its own words, and most are lost at the reset:

| Setting | How it's done today | Kept? |
| :-- | :-- | :-- |
| The date and time | `date 2026-12-30 15:04` | Yes on a 2.0A (its time chip); no on a 1.8 |
| The shell | A line in a file you write, `/sd/0/lib/shell` | Yes |
| The characters' size | `echo mode 40x30 >/dev/vid/ctl` | No |
| The colours | Two bytes a colour, written to `/dev/vid/pal` | No |
| The font | `cat /lib/font/cp437 >/dev/vid/font` | No |
| VGA, NTSC or RGB | `echo output ntsc >/dev/vid/ctl` | No |
| The volume | `echo volume 50 >/dev/sndctl` | No |
| The serial speed | `echo b115200 >/dev/serctl` | No |
| The bar at the top | `echo bar off >/dev/wctl` | No |

To keep the others now, you copy `/rom/lib/boot` to the card and add to it.  That copy then hides the ROM's own, also after a new
ROM has changed it.

---

### **2. What it looks like**

```
 Hydra setup

 > Date and time   2026-12-30 15:04:22
   Shell           HyForth
   Text size       80 x 60
   Colours         Grey on black
   Font            Latin
   Screen output   VGA
   Volume          100
   Serial speed    9600
   Bar             Top

 Up, Down: choose   Left, Right: change
 Enter: type the time
 S: keep, and leave   Q: put them back
```

* **It fits 40 x 24**, so it works on a serial terminal and in the screen's biggest characters.
* **Left and Right change a setting at once.**  Enter opens the date and time to be typed.  `j`, `k`, `h` and `l` are the arrows too.
* **Q puts back** what was there when `setup` started.  The clock is the exception: a time that's set stays set.
* **What isn't there isn't shown**: without a Vera X, the four lines about the screen are left out.
* **Without a card**, the settings work until the reset, and `setup` says that they can't be kept.

**From a script or a lesson**, the same without the menu:

```
setup volume 50          one setting changed, and kept
setup -l                 all of them, a line each
```

---

### **3. The settings**

| Setting | Choices | Note |
| :-- | :-- | :-- |
| Date and time | Typed | The time chip is set too, if there is one |
| Shell | HyForth, HyBASIC, hylang, rc | For windows opened from then on |
| Text size | 80 x 60, 80 x 30, 40 x 30 | |
| Colours | Grey on black, green, amber, black on white, blue | The console's 16 colours, a set each, so programs that use colours still work |
| Font | Latin, the PC's | The two there are |
| Screen output | VGA, NTSC, RGB | Asks: section 5 |
| Volume | 0 to 200, in tens | The bell rings at each change |
| Serial speed | 300 to 115200 | Asks: section 5 |
| Bar | Top, bottom, off | The console can't say where its bar is, so `setup` shows what's kept |

---

### **4. Where they're kept**

In `/sd/0/lib/settings`, a shell script:

```
# The Hydra's settings: setup writes this, and init runs it at each boot.
echo mode 80x30 >[2]/dev/null >'#v/ctl'
echo volume 50 >[2]/dev/null >'#a/sndctl'
```

* **Only what differs from the ROM's own is in it.**  A new ROM's defaults still arrive.
* **Lines that `setup` doesn't know, it leaves alone**, so you can add your own.
* **The shell stays in `/sd/0/lib/shell`**, where it is now.
* **It's written to a new file first**, which then takes the old one's name.  A power cut leaves the old file or
  the new one: if only the new one is there, `init` runs that.

`init` runs it after the boot script and the windows' set-up, whichever boot script that was.  With no such file, the boot takes no
longer than now.

---

### **5. Never locked out**

Two settings can leave you with nothing you can read: the serial speed, until your terminal is changed to match, and the
screen's output, on a monitor that can't show it.

* **Left and Right only choose these; Enter tries one.**  It asks this only of the console that could be lost: the output at the
  screen, the speed at the serial terminal.
* **After either, the menu asks "Can you read this?  Press Y."**  Without a Y in 30 seconds, the old one comes back, and nothing is
  kept.
* **An `S` held down through the reset** starts the ROM's boot script already.  It would also leave out the settings file.  The
  serial port starts at 9600 whatever was kept, so that S is heard at 9600.

A kept speed takes effect as the Hydra boots.  Until then its messages come at 9600.

---

### **6. The changes to the system**

* **`init`** (22% of its bank, measured): the settings file run, unless an S was held.
* **`vid`** (87% of its bank): when a program that claimed the screen ended, the driver wrote its own colours again, and its own font
  after `claim all`.  Colours you chose would have lasted only until the first such game.  It now puts back the console's 16 colours
  and its font as they were at the claim.  `reset` still gives the driver's own.  A new command, `colours RGBRGB...`, sets the 16
  (three hex digits each), so that the settings file can be read.
* **`setup`** itself: a C program of 12K.  It and `sed` are compressed on the ROM disk, which takes 4K more than before: the 16K bank that
  was free still is.

---

### **7. The steps**

| Step | What | Tested by |
| :-- | :-- | :-- |
| 1 | `init` runs the settings file; `vid` keeps the colours and the font | A boot with a file, without one, with a bad one, with S held; a program that claims the screen and ends |
| 2 | `setup NAME VALUE`, `setup -l`, and the file | Each setting made, kept, and there after a second boot; other people's lines left alone; the power cut after each block written |
| 3 | The menu | Keys typed, on a serial terminal of 80 x 24 and on the screen in each size; with no card and with no Vera X |
| 4 | The two that ask | Answered, and not answered |
| 5 | On the board (**not done**) | The menu on your screen and your terminal, 115200 kept through a reset |

---

### **8. Left out**

* **Formatting a card.**  `mkfs` does it, and it shouldn't be one key away in a menu.
* **The clock's trim.**  It needs a comparison over days: `date trim` stays.
* **A keyboard layout.**  The driver has only the US one.  Others would be a plan of their own.
* **Settings kept in the time chip's 64 bytes**, for a Hydra without a card: only a 2.0A has the chip.

---

### **9. Decided**

1. **It's in the ROM**, so it's there with a new, empty card, which is when it's wanted most.
2. **The settings are those of section 3.**
