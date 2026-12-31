#include "explored_rooms.h"
#include "explored_store.h"
#include "room_floor.h"
#include "test_support.h"

#include <array>
#include <filesystem>
#include <bit>
#include <chrono>
#include <fstream>
#include <string>
#include <thread>
#include <windows.h>

using namespace D2RAccess;
using CollisionWorld::Position;

namespace {

// Seen and visited are two rings: standing in a room implies having seen it,
// seeing it implies nothing about standing in it.
void TwoMemories() {
	ExploredRooms::Memory memory;
	Check(!memory.Known(5), "a level with no room seen is unknown");
	Check(memory.Mark(5, 10, 10), "the first sighting of a room is news");
	Check(!memory.Mark(5, 10, 10), "the second is not");
	Check(memory.Explored(5, 10, 10) && !memory.Visited(5, 10, 10), "seen is not visited");
	Check(memory.Visit(5, 10, 10) && memory.Visited(5, 10, 10), "standing in it is, once");
	Check(!memory.Visit(5, 10, 10), "and only once");
	Check(memory.Visit(5, 12, 10) && memory.Explored(5, 12, 10), "visiting an unseen room also sees it");
	Check(memory.Known(5) && !memory.Known(6), "only the level with a room seen is known");
	Check(memory.Count(5) == 2 && memory.VisitedCount(5) == 2, "counts follow both rings");
	memory.Forget();
	Check(memory.Count(5) == 0 && !memory.Known(5), "a new game forgets everything");
}

// What is written is what is read back, level by level, and merging never
// takes a room away.
void RoundTrip() {
	ExploredRooms::Memory memory;
	memory.Mark(2, 4, 4);
	memory.Visit(2, 8, 4);
	memory.Visit(3, 0, 0);
	Check(memory.Dirty(), "changes make the memory dirty");
	const auto all = memory.Serialize();
	Check(memory.Dirty(), "serializing before a successful write keeps changes dirty");
	Check(all == "2 4 4 s\n2 8 4 v\n3 0 0 v\n", "one room per line, seen or visited: " + all);
	Check(memory.Serialize(2) == "2 4 4 s\n2 8 4 v\n", "one level alone can be written");
	ExploredRooms::Memory copy;
	copy.Merge(all);
	Check(copy.Explored(2, 4, 4) && !copy.Visited(2, 4, 4) && copy.Visited(2, 8, 4) && copy.Visited(3, 0, 0),
		"the copy has every room with its own ring");
	Check(!copy.Dirty(), "what was read is not a change to write back");
	copy.Merge("2 4 4 v\nnonsense\n7 1\n");
	Check(copy.Visited(2, 4, 4), "merging upgrades seen to visited");
	Check(copy.Count(7) == 0, "a line that does not parse is skipped whole");
}

std::filesystem::path Directory(const char* name) {
	const auto path = std::filesystem::temp_directory_path() /
		("d2r-access-exploration-" + std::to_string(GetCurrentProcessId())) / name;
	std::filesystem::remove_all(path);
	std::filesystem::create_directories(path);
	return path;
}
void WriteText(const std::filesystem::path& path, const std::string& text) {
	std::ofstream out(path, std::ios::binary);
	out << text;
}

// The tiles the automap can draw in a room are kept with it, across games and archive versions.
void Drawable() {
	ExploredRooms::Memory memory;
	memory.Mark(6, 10, 10);
	memory.Visit(6, 14, 10);
	Check(memory.Drawable(6, 10, 10) == 0, "a room never measured has no count");
	Check(memory.SetDrawable(6, 10, 10, 120) && !memory.SetDrawable(6, 10, 10, 120), "a count is news once");
	const auto snapshot = memory.Snapshot(6);
	Check(snapshot.size() == 2 && snapshot[0].drawable == 120 && snapshot[1].drawable == 0, "the snapshot carries the counts");
	ExploredRooms::Memory later;
	later.SetDrawable(6, 10, 10, 90);
	later.Merge(6, {{10, 10, false, 120}, {14, 10, true, 64}});
	Check(later.Drawable(6, 10, 10) == 90 && later.Drawable(6, 14, 10) == 64, "a merge fills unknown counts and keeps a measured one");
	const auto kept = ExploredStore::UnionRooms({{1, 1, false, 0}, {2, 2, false, 50}}, {{1, 1, true, 70}, {2, 2, false, 40}});
	Check(kept.size() == 2 && kept[0].visited && kept[0].drawable == 70 && kept[1].drawable == 50,
		"a known count beats an unknown one, the larger of two wins");

	const auto directory = Directory("drawable");
	const ExploredStore::Key map{0xABCD1234u, 6, 0x2222};
	ExploredStore::Store::Table table;
	table[map] = {{{10, 10, true, 120}, {14, 10, false, 0}}, 1};
	Check(ExploredStore::WriteTable(directory, table), "counts save");
	ExploredRooms::Memory read;
	Check(ExploredStore::ReadArchive(directory, map, read) && read.Drawable(6, 10, 10) == 120 && read.Drawable(6, 14, 10) == 0,
		"the archive keeps the counts");
	std::ifstream in(ExploredStore::ArchiveFile(directory), std::ios::binary);
	char magic[8]{};
	in.read(magic, sizeof magic);
	in.close();
	Check(std::string(magic, sizeof magic) == "D2REXP05", "the archive is version 5");

	// A version 3 archive: nine bytes a room, no count.
	std::vector<uint8_t> bytes{'D', '2', 'R', 'E', 'X', 'P', '0', '3'};
	const auto put = [&bytes](uint64_t value, int count) {
		for (int i = 0; i < count; ++i) bytes.push_back(static_cast<uint8_t>(value >> (i * 8)));
	};
	put(1, 4); put(0xABCD1234u, 4); put(6, 4); put(0x2222, 8); put(5, 8); put(1, 4); put(20, 4); put(20, 4); put(2, 1); put(0, 2);
	uint64_t hash = 14695981039346656037ull;
	for (const uint8_t byte : bytes) { hash ^= byte; hash *= 1099511628211ull; }
	put(hash, 8);
	{
		std::ofstream out(ExploredStore::ArchiveFile(directory), std::ios::binary | std::ios::trunc);
		out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	}
	ExploredRooms::Memory old;
	Check(ExploredStore::ReadArchive(directory, map, old) && old.Visited(6, 20, 20) && old.Drawable(6, 20, 20) == 0,
		"a version 3 archive still reads, its counts unknown");
	std::filesystem::remove_all(directory);
}
// 2026-12-30, the Blood Moor: H offered the eleven rooms of cliff at its right edge again in each game.
void RoomsWithoutFloor() {
	using ExploredRooms::Floor;
	using namespace CollisionWorld::Collision;
	const NativeRooms::Bounds room{100, 200, 102, 202};
	CollisionWorld::World world;
	world.walkingMask = 0x1C09; // the player's: walls, objects, doors and whoever stands there
	const auto floor = [&](std::vector<uint16_t> cells) {
		world.rooms = {{100, 200, 2, 2, std::move(cells)}};
		return RoomFloor::Of(world, room);
	};
	Check(floor({Wall, Blank, Wall, Blank}) == Floor::None, "nothing but wall and void is no floor");
	Check(floor({Wall, Wall, Wall, 0}) == Floor::Some, "one open cell is floor, though a river cuts it off from this side");
	Check(floor({Wall, Wall, Wall, Door}) == Floor::Some && floor({Wall, Wall, Wall, Object}) == Floor::Some, "a shut door or a barrel can give way");
	Check(floor({Wall, Wall, Wall, 0x1000}) == Floor::Some, "whoever stands there will go again");
	Check(RoomFloor::Of(world, {100, 202, 102, 204}) == Floor::Unknown && floor({Wall, Wall, Wall}) == Floor::Unknown,
		"a room not loaded, or not loaded whole, is not judged");
	world.view = 1;
	Check(floor({Wall, Wall, Wall, Wall}) == Floor::Unknown, "nor is one in a world with ground masked out of it");

	ExploredRooms::Memory memory;
	memory.Mark(2, 10, 10);
	Check(memory.SetFloor(2, 10, 10, Floor::None) && !memory.SetFloor(2, 10, 10, Floor::None) && memory.Floorless(2, 10, 10), "a room without floor is news once");
	Check(!memory.SetFloor(2, 10, 10, Floor::Unknown) && memory.Floorless(2, 10, 10), "a look that can't tell changes nothing");
	Check(!memory.Visited(2, 10, 10), "it does not count as stood in");
	Check(memory.SetFloor(2, 10, 10, Floor::Some) && !memory.Floorless(2, 10, 10), "ground that opens is taken back");
	memory.Merge(2, {{10, 10, false, 0, Floor::None}});
	Check(!memory.Floorless(2, 10, 10), "what this game has shown wins over what is stored");
	memory.Visit(2, 10, 10);
	Check(!memory.SetFloor(2, 10, 10, Floor::None) && !memory.Floorless(2, 10, 10), "a room stood in has floor");

	using ExploredStore::UnionRooms;
	const auto shut = UnionRooms({{1, 1, false, 0, Floor::None}}, {{1, 1}});
	Check(shut[0].floor == Floor::None, "a newer list that doesn't know keeps it");
	Check(UnionRooms({{1, 1, false, 0, Floor::None}}, {{1, 1, false, 0, Floor::Some}})[0].floor == Floor::Some
		&& UnionRooms({{1, 1, false, 0, Floor::None}}, {{1, 1, true}})[0].floor == Floor::Some, "one that knows better, or that it was stood in, does not");

	// Through the disk, taken back there too, and gone when the player forgets the level.
	const auto directory = Directory("floorless");
	const ExploredStore::Key map{0xABCD1234u, 2, 0x4444};
	const auto played = [&](std::vector<ExploredRooms::Room> rooms, bool forget = false) {
		ExploredStore::Store worker;
		Check(worker.Start(directory), "the store worker starts");
		for (int i = 0; i < 100 && !worker.Ready(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
		if (forget) worker.Forget(map);
		worker.Submit({{map, std::move(rooms)}});
		worker.Stop();
		ExploredRooms::Memory read;
		Check(ExploredStore::ReadArchive(directory, map, read), "the map reads back");
		return read;
	};
	auto read = played({{10, 10, true, 120}, {14, 10, false, 64, Floor::None}, {18, 10, false, 32}});
	Check(read.Floorless(2, 14, 10) && read.Explored(2, 14, 10) && !read.Visited(2, 14, 10) && read.Drawable(2, 14, 10) == 64
		&& !read.Floorless(2, 10, 10) && !read.Floorless(2, 18, 10) && !read.Dirty(), "a later game knows the room without floor, and no other");
	Check(played({{14, 10, false, 64}}).Floorless(2, 14, 10), "a game that never came near it keeps it");
	Check(!played({{14, 10, false, 64, Floor::Some}}).Floorless(2, 14, 10), "a game that saw ground there takes it back on the disk too");
	Check(played({{14, 10, false, 64, Floor::None}}).Floorless(2, 14, 10), "and it may be found again");
	Check(!played({{18, 10}}, true).Floorless(2, 14, 10), "forgetting the level forgets it");
	std::filesystem::remove_all(directory);
}

// The owner's explored maps are of version 4: every room, count and place of one has to be there after the change of format.
void VersionFour() {
	const auto directory = Directory("version4");
	std::vector<uint8_t> bytes{'D', '2', 'R', 'E', 'X', 'P', '0', '4'};
	const auto put = [&bytes](uint64_t value, int count) {
		for (int i = 0; i < count; ++i) bytes.push_back(static_cast<uint8_t>(value >> (i * 8)));
	};
	const auto text = [&](const std::string& words) { put(words.size(), 1); bytes.insert(bytes.end(), words.begin(), words.end()); };
	put(2, 4); // two maps
	put(0x11, 4); put(2, 4); put(0x1111, 8); put(5, 8);
	put(3, 4);
	for (const auto& [x, y, state, tiles] : {std::array{1000, 1100, 2, 120}, std::array{1008, 1100, 1, 64}, std::array{-8, 1108, 1, 0}}) {
		put(static_cast<uint32_t>(x), 4); put(static_cast<uint32_t>(y), 4); put(state, 1); put(tiles, 4);
	}
	put(1, 2);
	put(9, 4); put(0x10002, 8); put(std::bit_cast<uint64_t>(102.5), 8); put(std::bit_cast<uint64_t>(207.0), 8); put(8, 4); put(4, 1); put(3, 1);
	text("Den of Evil"); text("To The Den of Evil");
	put(0x22, 4); put(3, 4); put(0x2222, 8); put(6, 8);
	put(1, 4); put(20, 4); put(20, 4); put(2, 1); put(7, 4);
	put(0, 2);
	uint64_t hash = 14695981039346656037ull;
	for (const uint8_t byte : bytes) { hash ^= byte; hash *= 1099511628211ull; }
	put(hash, 8);
	{
		std::ofstream out(ExploredStore::ArchiveFile(directory), std::ios::binary);
		out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	}
	const auto complete = [&](const char* when) {
		ExploredStore::Store::Table table;
		Check(ExploredStore::ReadTable(directory, table) && table.size() == 2, std::string("both maps are there ") + when);
		const auto& moor = table[{0x11, 2, 0x1111}];
		Check(ExploredStore::SameRooms(moor.rooms, {{-8, 1108, false, 0}, {1000, 1100, true, 120}, {1008, 1100, false, 64}})
			|| ExploredStore::SameRooms(moor.rooms, {{1000, 1100, true, 120}, {1008, 1100, false, 64}, {-8, 1108, false, 0}}), std::string("each room, stood in or seen, with its count ") + when);
		Check(moor.places == std::vector<ExploredStore::Place>{{9, 0x10002, 102.5, 207, 8, "Den of Evil", 4, 3, "To The Den of Evil"}}, std::string("and each place ") + when);
		Check(ExploredStore::SameRooms(table[{0x22, 3, 0x2222}].rooms, {{20, 20, true, 7}}), std::string("and the other map ") + when);
	};
	complete("as version 4 is read");
	ExploredStore::Store worker;
	Check(worker.Start(directory), "the store worker starts on version 4");
	for (int i = 0; i < 100 && !worker.Ready(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
	worker.Submit({{{0x33, 4, 0x3333}, {{40, 40, false, 0, ExploredRooms::Floor::None}}}});
	worker.Stop();
	ExploredRooms::Memory added;
	Check(ExploredStore::ReadArchive(directory, {0x33, 4, 0x3333}, added) && added.Floorless(4, 40, 40), "the next save writes the new version");
	ExploredStore::Store::Table table;
	Check(ExploredStore::ReadTable(directory, table) && table.erase({0x33, 4, 0x3333}) == 1 && ExploredStore::WriteTable(directory, table), "without the map just added");
	complete("after it was written again");

	// The state of a room without floor came with version 5: in an older file that byte is damage.
	const auto older = [&](char version) {
		std::ifstream in(ExploredStore::ArchiveFile(directory), std::ios::binary);
		std::vector<uint8_t> file{std::istreambuf_iterator<char>(in), {}};
		in.close();
		file[7] = static_cast<uint8_t>(version);
		file.resize(file.size() - 8);
		uint64_t sum = 14695981039346656037ull;
		for (const uint8_t byte : file) { sum ^= byte; sum *= 1099511628211ull; }
		for (int i = 0; i < 8; ++i) file.push_back(static_cast<uint8_t>(sum >> (i * 8)));
		std::ofstream out(ExploredStore::ArchiveFile(directory), std::ios::binary | std::ios::trunc);
		out.write(reinterpret_cast<const char*>(file.data()), static_cast<std::streamsize>(file.size()));
	};
	table[{0x33, 4, 0x3333}] = {{{40, 40, false, 0, ExploredRooms::Floor::None}}, 9};
	Check(ExploredStore::WriteTable(directory, table) && ExploredStore::ReadTable(directory, table), "it reads as version 5");
	older('4');
	Check(!ExploredStore::ReadTable(directory, table), "and not as version 4");
	std::filesystem::remove_all(directory);
}

// Distinct generated maps, including layouts of the same level, stay separate.
void Store() {
	const std::vector<NativeLevelExits::LevelRoom> rooms{{{10, 10, 8, 8}, true}, {{18, 10, 8, 8}, false}};
	const std::vector<NativeLevelExits::LevelRoom> reordered{{{18, 10, 8, 8}, false}, {{10, 10, 8, 8}, true}};
	const std::vector<NativeLevelExits::LevelRoom> other{{{10, 10, 8, 8}, true}, {{18, 18, 8, 8}, false}};
	const auto digest = ExploredStore::LayoutDigest(rooms);
	Check(digest == ExploredStore::LayoutDigest(reordered), "the digest does not depend on the game's list order");
	Check(digest != ExploredStore::LayoutDigest(other), "a different layout digests differently");
	const auto directory = Directory("roundtrip");
	const ExploredStore::Key first{0xABCD1234u, 2, digest}, otherLayout{0xABCD1234u, 2, ExploredStore::LayoutDigest(other)};
	ExploredStore::Store::Table table;
	table[first] = {{{10, 10, true}, {18, 10, false}}, 1};
	table[otherLayout] = {{{18, 18, true}}, 2};
	Check(ExploredStore::WriteTable(directory, table), "one archive saves distinct layouts");
	ExploredRooms::Memory loaded;
	Check(ExploredStore::ReadArchive(directory, first, loaded) && loaded.Visited(2, 10, 10)
		&& loaded.Explored(2, 18, 10) && !loaded.Visited(2, 18, 10), "seen and visited survive the binary roundtrip");
	ExploredRooms::Memory separate;
	Check(ExploredStore::ReadArchive(directory, otherLayout, separate) && separate.Visited(2, 18, 18)
		&& !separate.Explored(2, 10, 10), "another layout with the same level id is isolated");
	ExploredStore::Store worker;
	Check(worker.Start(directory), "the store worker starts");
	worker.Submit({{first, {{30, 30, true}}}});
	for (int i = 0; i < 100 && !worker.Ready(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
	Check(worker.Ready() && worker.Load(first, loaded), "a tick loads cached rooms without disk I/O");
	Check(loaded.Visited(2, 30, 30) && loaded.Visited(2, 10, 10),
		"disk records merge with updates submitted during startup");
	worker.Submit({{first, {{20, 20, true}}}});
	worker.Stop();
	ExploredRooms::Memory updated;
	Check(ExploredStore::ReadArchive(directory, first, updated) && updated.Visited(2, 20, 20)
		&& updated.Visited(2, 10, 10) && updated.Visited(2, 30, 30), "shutdown flushes queued updates and keeps imported progress");
	std::filesystem::remove_all(directory);
}
// Shift+O: the level starts over, here and on disk; its places stay known.
void ForgetLevel() {
	ExploredRooms::Memory memory;
	(void)memory.Visit(5, 10, 10);
	(void)memory.Mark(6, 20, 20);
	memory.Forget(5);
	Check(!memory.Known(5) && memory.Explored(6, 20, 20), "forgetting one level keeps the others");
	const auto directory = Directory("forget");
	const ExploredStore::Key map{0xABCD1234u, 9, 0x3333};
	const ExploredStore::Place stairs{9, 0x10002, 102.5, 207, 13, "Al nivel 2 de la Cueva", 4, 3, "To The Cave Level 2"};
	ExploredStore::Store worker;
	Check(worker.Start(directory), "the store worker starts");
	for (int i = 0; i < 100 && !worker.Ready(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
	worker.Submit({{map, {{20, 20, true}}, {stairs}}});
	worker.Forget(map);
	worker.Submit({{map, {{30, 30, false}}}});
	worker.Stop();
	ExploredRooms::Memory read;
	std::vector<ExploredStore::Place> places;
	Check(ExploredStore::ReadArchive(directory, map, read, &places) && !read.Explored(9, 20, 20) && read.Explored(9, 30, 30)
		&& places.size() == 1, "a forgotten map keeps only the rooms seen since, and all its places");
	std::filesystem::remove_all(directory);
}
void Migration() {
	const auto directory = Directory("migration");
	const auto valid = directory / "explored-ABCD1234-2-0123456789ABCDEF.txt";
	const auto malformed = directory / "explored-ABCD1234-3-0123456789ABCDEF.txt";
	const auto unrelated = directory / "notes.txt";
	WriteText(valid, "2 10 10 s\n2 20 20 v\n");
	WriteText(malformed, "3 9 9 v\n2 8 8 s\n3 999999999999999999 10 v\n"); // valid row plus mismatched and overflowing rows
	WriteText(unrelated, "keep me");
	bool cleanupIncomplete = false;
	Check(ExploredStore::MigrateDirectory(directory, &cleanupIncomplete) && cleanupIncomplete,
		"valid legacy rows migrate while a partially damaged file is reported and retained");
	ExploredRooms::Memory memory;
	Check(ExploredStore::ReadArchive(directory, {0xABCD1234u, 2, 0x0123456789ABCDEFull}, memory)
		&& memory.Explored(2, 10, 10) && !memory.Visited(2, 10, 10) && memory.Visited(2, 20, 20),
		"migration preserves both room flags under the old map key");
	Check(!std::filesystem::exists(valid) && std::filesystem::exists(malformed) && std::filesystem::exists(unrelated),
		"only a verified imported legacy file is removed");
	ExploredRooms::Memory partial;
	Check(ExploredStore::ReadArchive(directory, {0xABCD1234u, 3, 0x0123456789ABCDEFull}, partial)
		&& partial.Visited(3, 9, 9) && partial.Count(3) == 1,
		"a damaged legacy file contributes its valid row without inventing an overflowed coordinate");
	std::filesystem::remove_all(directory);
}
void FailureAndBounds() {
	const auto directory = Directory("failure");
	ExploredStore::Store::Table table;
	const ExploredStore::Key first{1, 2, 3};
	table[first] = {{{10, 10, true}}, 1};
	Check(ExploredStore::WriteTable(directory, table), "initial archive saves");
	const auto before = std::filesystem::file_size(ExploredStore::ArchiveFile(directory));
	table[{2, 2, 3}] = {{{20, 20, true}}, 2};
	std::filesystem::create_directory(directory / "explored.dat.tmp");
	Check(!ExploredStore::WriteTable(directory, table), "a blocked temporary path fails without replacement");
	ExploredRooms::Memory memory;
	memory.Visit(2, 20, 20);
	(void)memory.Serialize(2);
	Check(memory.Dirty(), "the snapshot remains dirty when persistence fails");
	ExploredRooms::Memory prior;
	Check(std::filesystem::file_size(ExploredStore::ArchiveFile(directory)) == before
		&& ExploredStore::ReadArchive(directory, first, prior) && prior.Visited(2, 10, 10)
		&& !ExploredStore::ReadArchive(directory, {2, 2, 3}, prior), "failed save leaves the last good archive intact");
	std::filesystem::remove(directory / "explored.dat.tmp");
	Check(ExploredStore::WriteTable(directory, table), "the same pending data saves on retry");
	for (uint32_t seed = 3; seed <= 405; ++seed) table[{seed, 2, 3}] = {{{int(seed), 0, false}}, seed};
	Check(ExploredStore::WriteTable(directory, table), "a crowded archive is pruned and saved");
	ExploredStore::Store::Table bounded;
	Check(ExploredStore::ReadTable(directory, bounded) && bounded.size() == ExploredStore::MaxEntries
		&& bounded.find(first) == bounded.end(), "the oldest key goes before the 400-key bound is exceeded");
	const auto goodSize = std::filesystem::file_size(ExploredStore::ArchiveFile(directory));
	bounded[{999, 2, 3}] = {std::vector<ExploredRooms::Room>(ExploredStore::MaxArchiveBytes / 9 + 1), 999};
	Check(!ExploredStore::WriteTable(directory, bounded)
		&& std::filesystem::file_size(ExploredStore::ArchiveFile(directory)) == goodSize,
		"an oversized single map cannot replace the bounded last-good archive");
	const auto legacy = directory / "explored-00000001-2-0000000000000003.txt";
	WriteText(legacy, "2 30 30 v\n");
	WriteText(ExploredStore::ArchiveFile(directory), "truncated");
	Check(!ExploredStore::MigrateDirectory(directory) && std::filesystem::exists(legacy),
		"a malformed archive is never overwritten and legacy progress is retained");
	std::filesystem::remove_all(directory);
}

// The fixed places found on one map are kept with its rooms, in a later game
// too, and never offered on a regenerated one.
void Places() {
	using ExploredStore::Place;
	std::vector<Place> known;
	const Place stairs{9, 0x10002, 102.5, 207, 13, "Al nivel 2 de la Cueva", 4, 3, "To The Cave Level 2"},
		border{3, 0x20003, 300, 400, 3, "Llanuras Frías", 4, 3, "Cold Plains"};
	const Place waypoint{77, 0x50006, 80, 90, 0, "Punto de viaje", 4, 5};
	using ExploredStore::Novelty;
	Check(ExploredStore::Classify(known, stairs, 0) == Novelty::Find, "a place not on the map's list is a find");
	Check(ExploredStore::Classify(known, border, 3) == Novelty::WayBack && ExploredStore::Classify(known, border, 2) == Novelty::Find,
		"the exit back to the level the player came from is not a find");
	Check(ExploredStore::Classify(known, waypoint, 0) == Novelty::Find, "a waypoint, which leads nowhere, is a find");
	Check(ExploredStore::MergePlaces(known, {stairs, border, waypoint}) && known.size() == 3, "new places are added");
	Check(ExploredStore::Classify(known, stairs, 0) == Novelty::Known, "a place already listed, restored or seen, is known");
	Place loaded = stairs;
	loaded.id = 4711, loaded.x = 102;
	Check(!ExploredStore::MergePlaces(known, {loaded}) && known[0] == stairs,
		"the loaded warp at the same place is the same exit, and does not rewrite it");
	Place renamed = stairs;
	renamed.name = "To Cave Level 2";
	Check(ExploredStore::MergePlaces(known, {renamed}) && known[0].name == "To Cave Level 2" && known.size() == 3,
		"a newer name replaces the stored one");
	Place keyed = waypoint;
	keyed.nameKey = "Waypoint";
	Check(ExploredStore::MergePlaces(known, {keyed}) && known[2].nameKey == "Waypoint", "a place found again gains its name key");
	Place nowhere = border, oversized = border;
	nowhere.identity = 0;
	oversized.identity = 0x30004, oversized.name.assign(ExploredStore::MaxPlaceName + 1, 'x');
	Place oversizedKey = border;
	oversizedKey.identity = 0x30005, oversizedKey.nameKey.assign(ExploredStore::MaxPlaceName + 1, 'x');
	Check(!ExploredStore::MergePlaces(known, {nowhere, oversized, oversizedKey}) && known.size() == 3,
		"an unplaceable or oversized place is skipped");
	const Place stone{21, 0x40001, 500, 600, 0, "Piedra de Cairn", 2, 9}, sameStone{22, 0x40001, 500, 600, 0, "Piedra de Cairn", 2, 9},
		secondStone{23, 0x40002, 505, 600, 0, "Piedra de Cairn", 2, 9}, tree{24, 0x40003, 700, 600, 0, "Árbol de Inifuss", 2, 9},
		chest{25, 0x40004, 710, 600, 0, "Piedra de Cairn", 2, 7};
	Check(!ExploredStore::Namesake(known, stone), "the first stone of its name has no namesake");
	std::vector<Place> quests{stone};
	Check(!ExploredStore::Namesake(quests, sameStone), "the same stone seen again is known, not a namesake");
	Check(ExploredStore::Namesake(quests, secondStone), "a second stone of the same name is a namesake");
	Check(!ExploredStore::Namesake(quests, tree), "another quest object is a find of its own");
	Check(!ExploredStore::Namesake(quests, chest), "a namesake shares the category too");
	std::vector<Place> many;
	for (uint64_t i = 1; i <= ExploredStore::MaxPlaces + 5; ++i) many.push_back({1, i, 1, 1, 0, "x"});
	std::vector<Place> bounded;
	ExploredStore::MergePlaces(bounded, many);
	Check(bounded.size() == ExploredStore::MaxPlaces, "a level keeps a bounded number of places");

	const auto directory = Directory("places");
	const ExploredStore::Key map{0xABCD1234u, 9, 0x1111}, regenerated{0xABCD1234u, 9, 0x2222};
	ExploredStore::Store::Table table;
	table[map] = {{{10, 10, true}}, 1, known};
	table[regenerated] = {{{50, 50, true}}, 2};
	Check(ExploredStore::WriteTable(directory, table), "rooms and places save together");
	ExploredRooms::Memory memory;
	std::vector<Place> read;
	Check(ExploredStore::ReadArchive(directory, map, memory, &read) && read == known && memory.Visited(9, 10, 10),
		"places survive the binary roundtrip exactly, kinds, half subtiles and names included");
	read = known;
	Check(ExploredStore::ReadArchive(directory, regenerated, memory, &read) && read.empty(),
		"another layout of the same level has none of them");

	// An archive written before places were kept still reads, and the next save upgrades it.
	std::vector<uint8_t> bytes{'D', '2', 'R', 'E', 'X', 'P', '0', '1'};
	const auto put = [&bytes](uint64_t value, int count) {
		for (int i = 0; i < count; ++i) bytes.push_back(static_cast<uint8_t>(value >> (i * 8)));
	};
	put(1, 4); put(0xABCD1234u, 4); put(9, 4); put(0x1111, 8); put(5, 8); put(1, 4); put(20, 4); put(20, 4); put(2, 1);
	uint64_t hash = 14695981039346656037ull;
	for (const uint8_t byte : bytes) { hash ^= byte; hash *= 1099511628211ull; }
	put(hash, 8);
	std::filesystem::remove(ExploredStore::ArchiveFile(directory));
	{
		std::ofstream out(ExploredStore::ArchiveFile(directory), std::ios::binary);
		out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	}
	ExploredRooms::Memory old;
	read = known;
	Check(ExploredStore::ReadArchive(directory, map, old, &read) && old.Visited(9, 20, 20) && read.empty(),
		"a rooms-only archive loads with no places");

	ExploredStore::Store worker;
	Check(worker.Start(directory), "the store worker starts on the old archive");
	for (int i = 0; i < 100 && !worker.Ready(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
	worker.Submit({{map, {}, {stairs}}});
	ExploredRooms::Memory cached;
	read.clear();
	Check(worker.Ready() && worker.Load(map, cached, &read) && read.size() == 1 && read[0] == stairs && cached.Visited(9, 20, 20),
		"a place found this game is cached with the map's stored rooms");
	worker.Stop();
	std::ifstream in(ExploredStore::ArchiveFile(directory), std::ios::binary);
	char magic[8]{};
	in.read(magic, sizeof magic);
	in.close();
	read.clear();
	Check(std::string(magic, sizeof magic) == "D2REXP05" && ExploredStore::ReadArchive(directory, map, old, &read)
		&& read.size() == 1 && read[0] == stairs, "shutdown writes the places, upgrading the archive");

	// An archive written before name keys were kept reads its places without one.
	bytes = {'D', '2', 'R', 'E', 'X', 'P', '0', '2'};
	put(1, 4); put(0xABCD1234u, 4); put(9, 4); put(0x1111, 8); put(5, 8); put(1, 4); put(20, 4); put(20, 4); put(2, 1);
	const std::string oldName = "Pantano Negro";
	put(1, 2); put(6, 4); put(0x60007, 8); put(std::bit_cast<uint64_t>(15640.0), 8); put(std::bit_cast<uint64_t>(5169.0), 8);
	put(6, 4); put(4, 1); put(3, 1); put(oldName.size(), 1);
	bytes.insert(bytes.end(), oldName.begin(), oldName.end());
	hash = 14695981039346656037ull;
	for (const uint8_t byte : bytes) { hash ^= byte; hash *= 1099511628211ull; }
	put(hash, 8);
	{
		std::ofstream out(ExploredStore::ArchiveFile(directory), std::ios::binary);
		out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	}
	read.clear();
	Check(ExploredStore::ReadArchive(directory, map, old, &read) && read.size() == 1 && read[0].name == oldName
		&& read[0].nameKey.empty() && read[0].destination == 6, "a version 2 archive loads its places with no name key");
	std::filesystem::remove_all(directory);
}

}

int main() {
	TwoMemories();
	RoundTrip();
	Drawable();
	RoomsWithoutFloor();
	VersionFour();
	Store();
	ForgetLevel();
	Migration();
	FailureAndBounds();
	Places();
	Passed();
	return 0;
}
