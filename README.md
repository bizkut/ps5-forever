# Forever Launcher

Run **Battle.net** on a jailbroken **PlayStation 5**.

Forever Launcher (`PPSA99030`) runs Battle.net and World of Warcraft through
Wine, using DirectX 12 on the PS5's own GPU. Choose the WoW version you want in
Battle.net: Retail, Classic, Classic Era, Anniversary, Forever, beta or PTR.
The launcher detects channel folders rather than keeping a list of versions.
The supplied settings use 4K output with HDR and frame generation.

In 01.000.014, Retail, Classic, Classic Era, Anniversary and the Forever beta
all start from Battle.net's **Play** button and were tested on a console.
Other channels, such as PTR or new versions, are detected the same way but have
not been tested; detection does not guarantee that every game build will render
or work online.

> [!NOTE]
> This launcher is for World of Warcraft. Other Battle.net games are not
> supported. A USB keyboard and mouse work in Battle.net and WoW.

> [!WARNING]
> **Alpha software.** Expect bugs. Forever Launcher is not made, approved or
> supported by Blizzard Entertainment, Sony Interactive Entertainment or Valve.
> Using unofficial software with an online game is at your own risk.

## Video

[![Watch Forever Launcher running on PS5](https://img.youtube.com/vi/hlHsBxf-G6Y/maxresdefault.jpg)](https://www.youtube.com/watch?v=hlHsBxf-G6Y)

## What's new in 01.000.024

- **Fixes Add-ons "The add-on service did not answer in time" / error 61
  after a PS5 restart.** The write helper's permission repair also opened up
  the Add-ons helper's private staging folder, and the Add-ons helper refuses
  to run from a folder others can write to. The write helper now leaves that
  folder alone, and the Add-ons helper locks it down again by itself, so
  affected consoles recover without any manual step.

## What's new in 01.000.023

- **The write helper now recovers by itself.** Forever checks it every 30
  seconds and starts it again if it stops answering. After a reset or deleted
  Forever data folder, the helper also takes over the new key instead of
  blocking until a PS5 restart, so Battle.net keeps fast disk writes and sees
  the real free space (not 16 GB).

## What's new in 01.000.022

- **Faster Battle.net downloads.** Each download connection now gets a larger
  network receive buffer (the PS5 stopped growing it at 128 KB), and Battle.net's
  archive writes are merged into fewer, larger disk writes. A WoW Forever update
  on one PS5 went from 6-7 MB/s to 11-14 MB/s; the gain depends on your line
  and on Blizzard's servers.
- **Fixes a Battle.net crash** when the WoW Forever page plays a video during an
  update: Chromium's audio service now runs inside Battle.net, so page renderers
  are not refused.
- **Battle.net opens on the WoW Forever page** when it starts.
- **Fixes Add-ons error 61** after running another homebrew app whose helper
  keeps port 9142 (for example Savage Wind). Forever's Add-ons helper now uses
  port 9143.

01.000.021 added PS5 VRR support for WoW at up to 120 Hz.

Older release notes are on the [releases page](https://github.com/bizkut/ps5-forever/releases).

## What you need

- A **jailbroken PS5** that can run homebrew apps. Tested on firmware 5.50.
- **[ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus)**, in a version that lets
  apps use `/data`. It installs the app; your games and settings live in `/data`.
- Enough **free space** on the console for the WoW versions you install: Classic
  versions need about 50–55 GB; Retail is much larger.
- A **Battle.net account** with access to the WoW version you want, with an
  **authenticator** enabled (see [Signing in to Battle.net](#signing-in-to-battlenet)).
- A **DualSense** controller. A USB keyboard also works.
- An **FTP server** on the console, only to add your own `Lossless.dll` or
  change settings files by hand. FSR 3 frame generation needs neither.

## Install

**ProsperoStore** (recommended): install
[ProsperoStore](https://github.com/darkxex/ProsperoStore/releases), then install
**Forever Launcher** from it. ProsperoStore also installs updates.

**By hand:**

1. Download `PPSA99030.zip` from the [latest release](https://github.com/bizkut/ps5-forever/releases/latest).
2. Unzip it. Copy the `PPSA99030` folder to a location ShadowMountPlus scans,
   such as `/data/homebrew/PPSA99030`. The app folder can also be on an external drive;
   games and settings remain in `/data/forever`.
3. Let ShadowMountPlus register it, then start **Forever Launcher** from the home screen.

## First start

1. The first start sets up the Windows files. This takes a few minutes. The app
   restarts by itself when it is done.
2. Forever Launcher downloads Blizzard's Battle.net installer and automatically
   continues past its fixed install-location page. Wait while Battle.net installs.
3. Sign in to Battle.net (see below).
4. In Battle.net, choose the World of Warcraft version you want, press
   **Install** and wait for the download, then press **Play**.

### Faster: copy WoW from a PC

If WoW is already installed on a PC, you can copy it to the console over your
home network instead of downloading it again. Battle.net then only checks the
files and downloads what is missing.

1. Start Forever Launcher once and install Battle.net (steps 1–3 above), then
   close the app.
2. On the PC, find your `World of Warcraft` folder. On Windows it is usually
   `C:\Program Files (x86)\World of Warcraft`. A Mac install
   (`/Applications/World of Warcraft`) works too; Battle.net replaces the Mac
   game files with the Windows ones.
3. With an FTP program, copy the whole folder, including the hidden files
   `.build.info` and `.product.db`, to the console as:

   ```text
   /data/forever/prefix/drive_c/Program Files (x86)/World of Warcraft
   ```

   Use a wired network if you can. Classic is about 50 GB; Retail is much larger.
4. Start Forever Launcher. In Battle.net, select the game. If it shows
   **Install**, use **Locate the game** below the button and choose
   `C:\Program Files (x86)\World of Warcraft`.
5. Battle.net checks the files and downloads only what is missing or newer.
   For a full check, use the gear next to **Play** → **Scan and Repair**.

Forever Launcher fixes the file permissions of copied folders at startup, so
you normally don't need to change them by hand. If it still says it can't
write to `/data/forever/prefix`, see [Troubleshooting](#troubleshooting).

## Signing in to Battle.net

- Sign in with your **email address and password**, and choose to get a **code by email**
  when Battle.net asks to confirm the sign-in.
- Your account needs an **authenticator** enabled.
- Signing in with **Google, Apple, Facebook, Xbox, PlayStation or any other
  third-party account is not supported.**
- Forever Launcher does not implement credential capture. Battle.net keeps its
  own sign-in token in your user data folder so you stay signed in.

## Controls

| Press | Does |
| --- | --- |
| **Options** | Opens or closes the Forever menu while Battle.net is open |
| **F12** on a USB keyboard | Opens or closes the Forever menu while Battle.net is open |
| **L2** | Escape in Battle.net (closes an open Battle.net dialog or dropdown) |
| **L3 + R3** (press both sticks briefly) | Opens the on-screen keyboard |
| Hold the touchpad (still, about 0.4 s) | Voice-to-Text: speech is typed into WoW chat |

The controller is turned on in WoW by default (WoW's own gamepad mode).

With Voice-to-Text enabled, hold the touchpad still and speak into the DualSense
microphone. A red-dot **Listening** panel appears in the middle of the screen
while recording and disappears on release. While the text is in the chat box,
**Cross** sends it, **Circle**
cancels, and **Square** opens the on-screen keyboard to edit. **L1/R1** cycle
the chat channel through **/s /p /i /g /raid /r**. The DualSense **Mute** button
mutes the microphone: a muted mic types nothing.

To help it spell names it cannot know, such as your guild or friends, list them
in `C:\Forever\voice-words.txt` (`/data/forever/prefix/drive_c/Forever/voice-words.txt`
over FTP), one per line or separated by commas; lines starting with `#` are
ignored. The list and the Voice language apply from the next hold.

In Battle.net, the mouse cursor hides after three seconds without pointer
movement. Move the pointer or click to show it again. A new visible cursor
shape also restarts the timer; the game's or app's own hidden cursor stays hidden.

## Forever menu

Open the menu over Battle.net with **Options**, or press **F12** on a USB
keyboard. Use the D-pad and Cross; press Circle or Options at the top level to
close, or click with a mouse. The menu can:

- turn frame generation, HDR and the performance overlay on or off;
- turn **Invert mouse scroll** on or off (USB mouse wheel only; on by default);
- turn **Voice-to-Text** On/Off (first use downloads a **574 MB speech model**,
  Whisper large-v3-turbo) and set its **Voice language**: **Auto** detects the
  language of each hold; **English** types English only and is the most
  accurate choice for English speech. After an update from an earlier release,
  Voice-to-Text keeps the previous model until you turn it Off, then On;
- browse, install, update and remove add-ons for the selected WoW version;
- install a curated starter pack;
- remove Battle.net while keeping installed games and their settings;
- remove and reinstall Battle.net from a fresh installer download;
- close Battle.net and the app (**Exit Battle.net**).

**Proximity Voice Chat** is coming later; it is not available yet.

Each app start shows a ten-second hint for **Options** over Battle.net.

Open **Add-ons** before pressing Play. L1/R1 cycles through detected installed
WoW channels; Left/Right switches Installed, Updates, Find and Starter packs.
Cross opens or installs, Square updates the
selected add-on, Triangle updates all, and R3 removes after a confirmation whose
default is Cancel. In Find, type on a USB keyboard or choose **Search…** for the
on-screen keyboard (results filter as you type); **Add from GitHub link…** accepts `owner/repo` or its GitHub
URL. CurseForge-only rows say so and cannot be installed. GitHub, WoWInterface
and TukUI entries work without a key. Changes load the next time WoW starts, or
after typing `/reload` in WoW.

Install and update stream the ZIP through a dedicated native archive worker
instead of writing or unpacking it through Wine. The worker hashes the received
bytes, extracts into `C:\Forever\AddonStaging` with bounded parallel workers,
makes every file durable, and returns only a staged tree. AddonForge still
checks file types and the selected WoW client's TOCs before same-drive renames
replace live add-on folders. Interrupted replacements recover when Add-ons
reopens; backups are retained if recovery cannot finish safely.

If Battle.net needs another web renderer process, Add-ons pauses and releases its
helper process instead of blocking Battle.net. Close and reopen **Add-ons** to
resume; the process limit and Battle.net's updater/game reserve stay unchanged.

Add-ons are checked against the selected channel's product and client version,
and go into that channel's own `Interface/AddOns` folder. Find and Starter packs
cover Retail (including PTR/beta), Classic MoP, Anniversary, Classic Era and
Forever. Find uses [Forever's own GitHub add-on catalogue](https://github.com/bizkut/github-wow-addon-catalogue),
derived from [layday's GPL-3.0 catalogue](https://github.com/layday/github-wow-addon-catalogue),
and compatible WoWInterface/Tukui entries. Our list refreshes daily and the
launcher checks it at most once every 24 hours; offline use keeps the last good
cache or the build's bundled snapshot.
**Add from GitHub link…** remains available. Unknown products say “Add-ons aren't
supported for this WoW version yet”; they never receive another flavour's files.

For Wago add-ons, choose **Wago key** on the Add-ons page. Wago gives the key
for add-on managers to its Patreon supporters: subscribe at
[addons.wago.io/patreon](https://addons.wago.io/patreon), then copy the key it
gives you. The API key on Wago's account page is for publishing add-ons and
does not work here. Type the key, or choose **Read from file** after saving it
as the first line of `C:\Forever\Addons\wago-key.txt` (up to 256 characters).
A successful import deletes the file. The key is saved locally by AddonForge;
**Remove key** clears it. If Wago cannot be reached, it is saved as **set (not
checked)**. Without a key, Wago-only add-ons show **Wago key required**; all
other sources work without one.

If frame generation currently uses `fg=auto`, selecting it turns it off;
selecting it again turns it on. Frame generation and the performance overlay
use their live settings files; HDR applies the next time WoW starts. After
removing Battle.net, close and start Forever Launcher to install it again.

## Frame generation

Frame generation shows extra, generated frames between the frames WoW draws,
so motion looks smoother at up to 120 Hz. It is **on by default** (2x) and picks
its method by itself:

- With **your own copy of `Lossless.dll`** from
  [Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/)
  (version 3.2.2.0, or a build with the same shaders), it uses Lossless Scaling's
  frame generation. The file is not included and never downloaded.
- Without it, it uses **AMD FSR 3** frame generation, which needs no extra file.

The GPU game role declares PS5's retail **VRR + high-frame-rate** metadata.
With VRR set to **Automatic** in the PS5's Screen and Video settings and an
HDMI 2.1 VRR display, the console can vary refresh while WoW runs. The game
still requests the measured 119.88 Hz mode for 120 Hz/frame generation and
falls back to 59.94 Hz when the display does not take it. Battle.net's
maintenance desktop keeps its normal output path. There is no separate
Forever menu switch: the console and display settings remain authoritative.

To use Lossless Scaling:

1. On your PC, find `Lossless.dll` in your Lossless Scaling folder
   (Steam: `steamapps/common/Lossless Scaling/`).
2. Copy it by FTP to the console as:

   ```text
   /data/forever/prefix/drive_c/Lossless.dll
   ```

3. Restart WoW.

Settings live in `/data/forever/prefix/drive_c/wineps5-fg.txt`. Changes apply
while the game runs, within a second.

```text
fg=on method=auto mult=2 flow=1.0
```

| Option | Values |
| --- | --- |
| `fg` | `on`, `off`, or `auto` (on only while WoW renders below 70 fps) |
| `mult` | `2`, `3` or `4` frames shown for every frame WoW draws |
| `flow` | `0.25` to `1.0`: lower is cheaper, `1.0` looks best (Lossless Scaling only) |
| `method` | `auto` (Lossless Scaling when `Lossless.dll` is there, else FSR 3), `lossless`, or `fsr3` |

The on-screen display settings are in `/data/forever/prefix/drive_c/wineps5-hud.txt`
(`hud=on` or `hud=off`, `pos=tl`, `scale=2`); the Forever menu changes `hud`
without replacing the other options.

## WoW settings

WoW starts with settings tuned for the PS5: 4K output at half render scale,
HDR on, and the controller enabled. Each detected installed channel gets the
preset only when its own `WTF/Config.wtf` is missing. Existing settings are not
overwritten. The Forever menu changes only `HDROutput` for every detected
channel, leaving other settings, including `HDRFactor`, alone.

Automatic discovery currently scans
`C:\Program Files (x86)\World of Warcraft`. Custom C: or W: installations can
launch from Battle.net Play, but are not yet included in automatic settings,
Add-ons discovery or direct start.

### Start one channel directly

Create `/data/homebrew/PPSA99030/wine/direct-game` with just the channel folder
name, for example `_classic_era_` or `_retail_`, then start Forever Launcher.
The file is consumed once. If that channel is missing or incomplete, the log
explains why and Battle.net opens; another channel is never chosen instead.
An empty file prefers Classic beta, then Forever, then another complete
installed channel.

## Where your data is

Everything that is yours is in **`/data/forever`**: Battle.net, WoW, your
settings, `Lossless.dll` and the shader cache. The app folder
(`/data/homebrew/PPSA99030`) holds only the app.

Updating the app replaces only the app folder. Your games and settings stay.

## Updating

- **ProsperoStore** shows updates and installs them.
- **By hand:** close the app and replace only its `PPSA99030` app folder
  with the folder from the new zip. Do not delete `/data/forever`.

Every start checks the app's Windows files in `/data/forever`, including Wine's
system DLLs, and repairs any that differ from the app's own copies, because
mismatched copies can crash games during startup. The first start after an
update checks every file once (about 15–20 seconds); later starts take less than
a second.

## Uninstalling

Delete the app from the home screen (or delete `/data/homebrew/PPSA99030`), then
delete `/data/forever` to remove Battle.net, WoW and your settings.

## Privacy and support data

- Release logs retain aggregate input-health counters, not raw keyboard records,
  key usages or modifiers.
- Treat `/data/forever` as sensitive shared Wine-prefix storage. Never include
  registry hives, browser profiles, session/account files or saved credentials in
  support bundles, and review Wine/application logs and screenshots before sharing.

## Troubleshooting

- **"Forever Launcher can't write to ..." (permission denied)**: the app
  restarts its file helper once to repair folder permissions under
  `/data/forever`, then tries again. If the message remains, close the app and,
  on a PC, use FTP to set `/data/forever` and everything in it to permission
  `777`; then start Forever Launcher again.
- **Drives:** only `C:` and `W:` work inside Wine; `Z:` and network shares are
  not supported.
- **"Forever Launcher cannot use /data" (error 2 or 30)**: `/data` is missing
  or read-only. Update ShadowMountPlus to a version that lets apps use `/data`.
- **Battle.net sign-in fails**: use the email code and make sure an authenticator is
  enabled on your account. Third-party sign-in is not supported.
- **Battle.net reports only about 17 GB free**: Windows disk-space queries use the
  write broker's real storage counters for `/data/forever`. If the broker is
  unavailable or is from an older app version, they fall back to the title's
  synthetic 16 GiB free-space answer. The kernel log identifies the source with
  `wine: title disk space source=broker` or `source=synthetic`; restart the updated
  app so it can replace an older broker.
- **Frame generation does nothing**: check that `wineps5-fg.txt` says `fg=on`.
  Open the Forever menu from Battle.net to turn the performance overlay on; it
  shows `FG LOSSLESS` or `FG FSR3`. For Lossless Scaling, the file must be
  exactly `/data/forever/prefix/drive_c/Lossless.dll`.
- **Logs**: the console's kernel log (port 3232) shows what the app is doing.
  Lines starting with `forever:` describe setup.

## Building from source

The release is built by [GitHub Actions](.github/workflows/release.yml) from the
public sources listed in [`ps5/release/deps.json`](ps5/release/deps.json).
See [BUILDING.md](BUILDING.md).

## Credits

Forever Launcher is built on the work of many projects. Thank you to all of them.
Licences and details are in [NOTICE.md](NOTICE.md).

- [Proton](https://github.com/ValveSoftware/Proton) by Valve: the base this project starts from.
- [Wine](https://www.winehq.org/): runs Windows programs (LGPL-2.1-or-later).
- [vkd3d-proton](https://github.com/HansKristian-Work/vkd3d-proton) by Hans-Kristian Arntzen
  and contributors: DirectX 12 on Vulkan (upstream LGPL-2.1-or-later;
  this frame-generation build GPL-3.0-or-later).
- [DXVK](https://github.com/doitsujin/dxvk) by Philip Rebohle and contributors: DXGI (zlib).
- [Mesa](https://mesa3d.org/) and its RADV Vulkan driver (MIT).
- [PS5_Mesa](https://github.com/mihawk-99/PS5_Mesa), [PS5_Vulkan](https://github.com/mihawk-99/PS5_Vulkan)
  and [PS5_PayloadSDK](https://github.com/mihawk-99/PS5_PayloadSDK) by mihawk-99: RADV, Vulkan
  and the SDK on PS5.
- [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) by John Törnblom.
- [Eden](https://eden-emu.dev/) emulator: the frame-generation port this project adapts (GPL-3.0-or-later).
- [ProsperoEden](https://github.com/blackbearreloaded/ProsperoEden): frame generation on PS5.
- [ps5-framegen](https://github.com/swordpdf/ps5-framegen) by swordpdf: FSR 3 frame generation host
  (GPL-3.0-or-later), with AMD [FidelityFX](https://gpuopen.com/fidelityfx-super-resolution-3/) shaders (MIT).
- [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) by PancakeTAS: the Vulkan Lossless Scaling frame-generation
  code that Eden's port builds on (GPL-3.0-or-later).
- [Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/) by THS: frame-generation shaders,
  used only from your own copy.
- [FreeType](https://freetype.org/), [GnuTLS](https://www.gnutls.org/),
  [Nettle](https://www.lysator.liu.se/~nisse/nettle/), [libtasn1](https://www.gnu.org/software/libtasn1/)
  and the [pacbrew](https://github.com/OpenAGC/pacbrew-repo) recipes that build them.
- [ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus) by drakmor,
  [ProsperoStore](https://github.com/blackbearreloaded/ProsperoStore) and the
  [PS5 homebrew catalog](https://github.com/blackbearreloaded/ps5-homebrew-catalog).
- Noto and Droid fonts (OFL / Apache-2.0) and Mozilla's root certificates (MPL-2.0).
- Mihawk's earlier Forever Launcher: generated placeholder artwork and runtime icon extraction (MIT).
- [stb_image](https://github.com/nothings/stb) by Sean Barrett and contributors: PNG decoding (MIT or public domain).

## Licence

Forever Launcher is licensed under the [GNU General Public License v3.0 or later](LICENSE).
Third-party components keep their own licences; see [NOTICE.md](NOTICE.md).

World of Warcraft, Battle.net and Blizzard are trademarks of Blizzard Entertainment, Inc.
PlayStation and PS5 are trademarks of Sony Interactive Entertainment Inc. All other
trademarks belong to their owners.
