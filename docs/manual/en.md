---
title: CrkwShout
subtitle: User manual · version 0.0.1
lang: en-GB
---

# What it does

CrkwShout streams the sound of your audio software over the internet. It is a VST® 3 effect for 64-bit Windows and Linux: the sound passes through it unchanged and, at the same time, goes to an Icecast or SHOUTcast server, or to a web radio that accepts it. Anyone who wants to listen connects there.

# Installing

Copy the whole `CrkwShout.vst3` folder to `C:\Program Files\Common Files\VST3`. On Linux, copy it to `~/.vst3`. Then scan for new plug-ins in your audio software and add CrkwShout as an effect on the master track.

To remove it, close your audio software and delete that folder.

# Going live

![The window before connecting](../images/ventana-en.png)

1. Fill in **Connection** with the details your server gave you.
2. In **Audio**, choose the format, sample rate and bitrate.
3. If you like, fill in **Stream details**: this is what your listeners see.
4. Click **Connect**.

When you see **Live** at the bottom, you are on air. The settings cannot be changed in the meantime. To finish, click **Disconnect**.

![The window during a broadcast](../images/directo-en.png)

# Broadcasting through the web

To broadcast on a web radio that accepts it, from anywhere, with no ports to open:

1. On the web, open the panel of your station, go to **Live** and prepare a broadcast. It gives you the address and the password.
2. Under **Protocol**, choose **Web (HTTPS)**.
3. Copy the address into **Server** and the password into its field. The port, the user name and the mount point are not needed.
4. Under **Audio**, keep MP3 and 44100 Hz, and choose 192 kbit/s at most.
5. Click **Connect**.

Listeners hear you 10 to 15 seconds later. From **Stream details**, only the artist and the title are used.

# Changing the title while live

Type in **Now playing** and click **Send title**. The broadcast does not stop.

# If the broadcast is cut

Tick **Reconnect if the connection drops** before going live and CrkwShout will try by itself, first after 2 seconds and then with longer waits, of up to 30 seconds. Meanwhile you will see **Reconnecting…**. Whatever plays during that time is not broadcast.

It keeps trying until it succeeds or you click **Disconnect**. It stops earlier if the server rejects your details several times in a row. If the first connection fails, it is not repeated: check the message.

The box is not ticked at first, and it is saved with the project.

# The fields

| Field | What to enter |
| --- | --- |
| Server | The server's address, without `http://`. Through the web, the whole address of the radio, such as `https://radio.example/radio` |
| Port | A number between 1 and 65535. The usual one is 8000 |
| User name | In Icecast it is usually `source` |
| Password | The broadcasting one, not the administrator's |
| Mount point | The name of your stream on the server, such as `/live` |
| Protocol | The type of server |
| Format | Every server accepts MP3 |
| Sample rate | 44100 or 48000 unless you are asked for another |
| Bitrate | Higher sounds better but needs a faster network |

The list of bitrates changes with the format and the sample rate: it only shows the ones that work.

The other settings are saved with your audio project.

**The password is not saved in the project.** You have to enter it each time you open it. That way you do not share it by accident when you give the project to someone else.

# Messages

| Message | What to do |
| --- | --- |
| Enter the server, the mount point or the password. | That detail is missing |
| The port must be a number between 1 and 65535. | Correct it. If you do not know it, try 8000 |
| That bitrate does not work with this format and sample rate. | Choose another one from the list |
| That sample rate does not work. | Choose 44100 or 48000 |
| The audio could not be prepared. | Try another format, bitrate or sample rate |
| Cannot connect. Check the server and the port. | Check both, and that the server is running |
| The server rejects these details | Check the user name, password and mount point. It also happens if someone else is already live on that mount point |
| The server does not answer. | Wait a little and connect again |
| The connection was lost. | Click **Connect** again, or tick **Reconnect if the connection drops** to have it done for you |
| The network is too slow for this bitrate. | Choose a lower bitrate |
| That address does not work. | Copy the one the web gives you, all of it |
| Through the web you can broadcast at 192 kbit/s and 44100 Hz at most. | Lower the bitrate or the sample rate |
| This protocol only accepts MP3. | Change the format to MP3 |
| Part of the audio was lost. | Your listeners missed a piece. Your project is not affected |
| The server did not accept the title. | The broadcast goes on. Try sending it again |

# Who can find your broadcast

CrkwShout asks the server to list your broadcast in the public directories, and you cannot change this from the window. If you do not want it listed, ask whoever runs the server to turn it off.

# Security

Through the web, with an address that begins with `https://`, the connection is encrypted. With the other protocols it is not: broadcast from a network you trust and do not use a password you have elsewhere.

# Help

Click **About** to see the version, the source code and the credits. From there, **Report a problem** opens the page where you can tell us about it. Do not put passwords in the message.

![About CrkwShout](../images/acerca-en.png)

CrkwShout is a new application inspired by ShoutVST, by Iunusov and Gargaj. MIT licence. VST is a registered trademark of Steinberg Media Technologies GmbH.
