Roadmap 0.5.0 | Windows x64 | Single-map performance test

Getting started
---------------
Extract this archive in a new writable location with a short path. Start
Test\Roadmap.exe. The title shows 0.5.0. The application creates its own
Worlds, Config and Logs beside the executable. No installer is needed.
Keep the last working copy. Use only one instance per test world.

To test an existing world, first close Roadmap and copy the entire world
folder into Test\Worlds. Use a copy so the working version stays independent.
Select Load World. Roadmap prepares the PNG on the first opening. Existing
Maps\Borders.rdb and document links retain the 0.4.2 format.

For a new world, choose a PNG in Canvas. Other formats must first be exported
as PNG. Save a real PNG, since changing a filename extension will not convert it.
A progress card appears. Cancel finishes the current operation before stopping.
An initial file copy or PNG decode can take time before progress starts.
For very large maps allow extra space for the original, a staged replacement
and tile data. A full uncompressed pyramid uses roughly 5.33 bytes per
original pixel plus edge padding. Compression depends on the map. The file
system on the destination drive must support the resulting file size.

What changed
------------
Maps\Roadmap.png    Original PNG retained for recovery and compatibility.
Maps\Terrain.rmt    Generated, indexed, multi-resolution terrain tiles.
Maps\Borders.rdb    Editable borders, summaries, colours and document links.

The renderer reads prepared tiles. Opening the world checks original size
and modification time. Terrain.rmt can be recreated by closing Roadmap,
moving just Terrain.rmt out of Maps, and reopening the world. Keep the PNG.
If manually replacing a PNG with the exact same size and timestamp, follow
that rebuild procedure. Using Change map inside Roadmap rebuilds every time.
An interrupted file copy may leave Maps\.import.tmp. With the app closed,
move that temporary file out before retrying. Keep all originals.

A tile is 512 by 512 pixels. Level 0 is the finest. Coarser images are built
by averaging neighbouring pixels. Tile blocks use Windows XPRESS or raw
pixels if compression would not save space. The source is flattened against
the dark canvas in the prepared data only. Import uses GDI+ and can require
significantly more memory than viewing. 65,536 per side is a format guard,
not a guarantee the PNG decoder, computer or file system will handle it.

Performance test
----------------
1. Use the image that caused lag previously. Let the progress card close.
2. Press F3 inside the world. Toggle it off with F3 for normal navigation.
3. Zoom with the wheel, drag while zoomed, and toggle both side menus.
4. Switch to Borders. Hover, draw, edit, then zoom and pan across borders.
5. Return to the main menu and reload. Unchanged maps should skip preparation.
6. Compare responsiveness at the same window size, with and without Borders.

F3 displays zoom, pyramid level, ready/visible tiles, decoded pool occupancy
and time for the map drawing pass in the last paint (including GdiFlush).
The measurement excludes input delay, final window presentation, and
background work. It is not FPS. Idle numbers stay fixed by design. A lower
resolution image can appear briefly during movement. Detail should resolve
when the visible tile count catches up. The cache retains up to 160 MiB
plus one overview. Other buffers, graphics resources and the rest of the app
are separate. Leaving the world releases the tile pool.

This version uses CPU sampling with nearest-neighbour display and GDI,
not Direct2D. Some thin features can shimmer at fractional zoom. Terrain
and border caches are separate. Highlighting and editing still incur CPU
costs for fills and outlines. No additional maps, modes or layers are enabled.

Development
-----------
Source is complete. To rebuild, open an x64 Native Tools Command Prompt for
Visual Studio and run Source\rebuild.cmd. It targets Test\Roadmap.exe.
The separate Changed-files.txt list identifies changes from 0.4.2 if you
want to merge only those files. Preserve your local edits before merging.
Maps\tiles.c holds the pack builder, reader, worker and sampling code.
Maps\map.c handles import and cache lifecycle. Maps\overlay.c composites
borders. Interface\atlas.c has F3. The build now links cabinet.lib.

Verification
------------
The Windows x64 executable was cross-built and inspected under Linux.
The tests use simulated controls, PNG input and graphics APIs, POSIX threads
and zlib in place of Windows XPRESS. Source/test.sh runs the regression tests.
LARGE_MAP_TEST=1 bash test.sh also runs the synthetic 16K map test.
Windows execution, native decoding, XPRESS and actual frame times remain
to be verified on Windows. The executable is unsigned.
