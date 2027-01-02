# For the School's IT Staff

<p class="fields">From <span></span> Needed by <span class="short"></span> Number of PCs <span class="short"></span></p>

From <span class="blank short"></span>, teams of four students will build and use a small computer, the **Hydra-16**.
Each team needs one PC that's theirs all year, in the same place. Please set these up, and try each one **with a
student's login**.

| ☐ | What | Why, and what to check |
|---|---|---|
| ☐ | A browser that opens the file `hydra-16-{{hybasic: hybasic ~ hylang: hylang ~ hyforth: hyforth}}.html` from the PC's own disk | It's an emulator: one page, with no network and no account. It has to be able to save a file to the PC, and open one |
| ☐ | A folder for the team, such as `C:\hydra-files` | The Hydra copies its work there. It must still be there tomorrow, so leave it out of any overnight clean-up. Please back it up each week |
| ☐ | The Hydra-16's files, in a folder that students can read | A ZIP file from github.com/danstruthers/hydra-16 (*Code*, *Download ZIP*) |
| ☐ | **Node.js**, the LTS version, from nodejs.org | It runs the project's own PC tool and emulator. Then, once, with a network: `npm install` in the folder `hydra-os/pc` |
| ☐ | The driver for the USB to RS-232 adapter | It makes a serial port, such as COM3. Students need to be allowed to open it |
| ☐ | The chip programmer's software and its USB driver, on every second PC | Look at which systems it runs on before you choose the PCs. Many are for Windows only |
| ☐ | On the teacher's PC only: the right to write a whole SD card | `base/tools/sdwrite.js` needs an administrator's prompt. It refuses to write to the disk the PC started from |

**The network.** Only one part of this uses it. The PC tool can fetch pages from other computers for the Hydra. Start
it with `--no-grid`, and it doesn't. It opens no port of its own, unless somebody starts it with `--9p`.

**The first test**, with the adapter plugged in. The second line should list the adapter's port:

```text
cd hydra-16/hydra-os/pc
node hydrapc.js --list
```

<p class="fields">Set up by <span></span> Date <span class="short"></span> Anything we should know <span></span></p>
