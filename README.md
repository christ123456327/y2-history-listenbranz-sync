# History for Y2Linux, with ListenBrainz sync

Your listening history on the Innioasis Y2, in the look of the Reborn player. It reads the `.scrobbler.log` that
Reborn writes, shows it with your own cover art, and syncs it with [ListenBrainz](https://listenbrainz.org) in both
directions.

<img width="480" height="360" alt="Cover Flow of the most played albums" src="https://github.com/user-attachments/assets/445d9a7b-06dd-4ebe-8a20-76ed190ec2e4" />

<img width="480" height="360" alt="Home screen" src="https://github.com/user-attachments/assets/9526c0b2-bd45-4535-9916-afac95831355" />

<img width="896" height="1344" alt="image" src="https://github.com/user-attachments/assets/122bec83-453a-4462-af2f-9763d0ba5cb1" />


## Features

- **Recent:** your plays from the past 7 days, grouped by day
- **Top Albums** (Cover Flow), **Top Artists** and **Top Songs** for 7 days, 30 days, a year or all time
- **Stats:** plays, listening time, streaks, the last 14 days and the time of day
- **Covers** from your own music: folder pictures and embedded art, chosen as Reborn chooses them
- **ListenBrainz sync:** sends your plays, gets your listens, skips what you already have
- **Covers from the web** for records with no picture on the player, from the
  [Cover Art Archive](https://coverartarchive.org)
- **Top list size:** 10, 25, **50** (default), 75, 100, 200 or all, for albums, artists and songs
- Japanese and other CJK titles

## Install

You need a Y2 running Y2Linux with Reborn, Beta 9.3.80 or newer.

1. Download `History.zip` and unzip it.
2. Copy the `history` folder into a folder named `Apps` on Internal Storage or the SD card, so that you have
   `Apps/history/manifest.json`.
3. On the player, hold **Back** on Reborn's Home. Choose History (it is dimmed) and then **Install**. It may read
   your storage and use the internet.
4. In Reborn, turn on **Settings > Music & Storage > Last.fm > Also Write .scrobbler.log**.
5. Play some music, then open History.

A song counts after you hear half of it, or 4 minutes of it. When you update, your saved history and settings stay.

## Set up ListenBrainz

1. Make a free account at [listenbrainz.org](https://listenbrainz.org).
2. Copy your **user token** from [listenbrainz.org/settings](https://listenbrainz.org/settings/).
3. Save it in a plain text file named `listenbrainz.txt` at the top of Internal Storage (the SD card works too).
4. Turn Wi-Fi on, open History and choose **Settings > Sync ListenBrainz**.

With no plays on the player yet, press **Select** on the first screen to sync.

> **Keep your token private.** Anyone who has it can add listens to your account. Do not put `listenbrainz.txt`
> in this repository or share it.

## How sync works

| Step | What happens |
|---|---|
| Get | Your listens come from ListenBrainz and join your history. |
| Compare | The same song and artist within 30 seconds is one play, so nothing is counted twice. |
| Send | Plays that ListenBrainz does not have are uploaded. Each is remembered and not sent again. |
| Covers | Records with no picture on the player get one from the Cover Art Archive. It is kept for offline use. |

Press **Back** during a sync to stop it. Sync runs only when you choose it.

**Limits**

- The first sync gets your newest 1,000 listens, not your whole account. ListenBrainz asks apps not to download
  full histories this way. Later syncs get what is new, up to 10,000 listens at a time.
- A listen that another app uploads late, with an old date, can be missed if newer listens have pushed it far back.
- ListenBrainz takes no plays from before October 2002, so set the player's clock.
- For a record with no picture, the app asks ListenBrainz which release it is, for up to 150 records in one sync.
  Sync again for the rest. A song ListenBrainz cannot match, or a release with no art, stays blank.

## Controls

| Where | Wheel | Select | Previous / Next / Play | Back |
|---|---|---|---|---|
| Home | Move | Open | | Leave |
| Recent | Move | Song details | Jump a day | Home |
| Top lists | Move | Details | Change the time range | Home |
| Stats | Change page | | Change the time range | Home |
| Settings | Move | Change | | Home |

## Settings

- **Sync ListenBrainz:** shows the account and the time of the last sync
- **Top List Size:** how far Top Albums, Top Artists and Top Songs go
- **Time Zone** and **Clock**
- **Reload Covers:** after you add music or change pictures
- **Clear History:** hides everything up to now in this app. Your log file and ListenBrainz are not changed. Plays
  you had not synced yet will not be sent.

## Privacy

The app reads your music storage. With sync, your artist, album and song names and play times go to ListenBrainz,
where listens are public. Cover requests go to the Cover Art Archive (hosted by the Internet Archive) and carry no
token.

## Build from source

Get the SDK from [SchulzCode/Y2Linux](https://github.com/SchulzCode/Y2Linux), then:

```sh
path/to/Y2Linux/sdk/y2app build .   # build for the player
path/to/Y2Linux/sdk/y2app pack .    # make the zip
path/to/Y2Linux/sdk/y2app sim . --files DIR   # try it on a PC; DIR/internal and DIR/sd are the storages
```

## Licenses

The code is MIT (see `LICENSE`). Open Sans and Noto Sans CJK are under the SIL Open Font License (see
`LICENSE-OpenSans-OFL.txt`).
