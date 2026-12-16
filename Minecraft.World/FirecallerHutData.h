// GENERATED tables live in FirecallerHutData.cpp (tools/convert_firecaller_hut.py). Do not edit the tables by hand.
// Structure data derived from the Illager Invasion 1.21.1 enumeration (pin b0cc41f, modLicense=MIT declared at the
// pin; no licence files were present at that pin -- see LICENSES/illager-invasion-structure-data.md).
// Pieces: 0 hut, 1 feature_crops, 2 feature_hay, 3 feature_obelisk, 4 feature_stable, 5 feature_well.
// Sockets: 0 west, 1 north_west, 2 south, 3 north_east. Features per socket, in draw order: crops, hay, obelisk,
// stable, well. Cell rows are x, y, z, tile, data, phase (0 explicit air, 1 solid, 2 fluid, 3 fragile). Keep cells
// are absent, so the runtime must never clear a piece volume or the unplaced base plate.
#pragma once

// piece, rotation, sx, sy, sz, cellCount, mobCount
extern const short FIRECALLER_PIECE_META[6][4][7];
extern const short *const FIRECALLER_PIECE_CELLS[6][4];
// mob (0 firecaller, 1 llama marker), then x, y, z in tenths of a block, per marker
extern const short *const FIRECALLER_PIECE_MOBS[6][4];
// bed halves per hut rotation: x, y, z, part (0 foot, 1 head); brown is a BedTileEntity variant, not tile data
extern const short FIRECALLER_BED[4][2][4];
// placements [global rotation]: piece, rotation, dx, dy, dz, relative to the unplaced base plate origin
extern const short FIRECALLER_HUT_PLACEMENT[4][5];
extern const short FIRECALLER_FEATURE_PLACEMENT[4][4][5][5];
// union of the hut and every candidate feature box: minx, miny, minz, maxx, maxy, maxz (inclusive)
extern const short FIRECALLER_CANDIDATE_BOX[4][6];
