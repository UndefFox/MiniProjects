const std = @import("std");

const g = @import("globals.zig");
const ar = @import("avx2prng.zig");




const cord = u16;
const alignedCord32 = std.array_list.Aligned(cord, .@"32");
const CORDS_PER_LINE = 16;

const ParticleArchetype = struct {
	char: u8,
	gravity: u16,
	positions_x: alignedCord32,
	positions_y: alignedCord32,



	fn init(char: u8, count: u32, gravity: u16) !ParticleArchetype {
		var result: ParticleArchetype = .{
			.char = char,
			.gravity = gravity,
			.positions_x = .empty,
			.positions_y = .empty,
		};

		try result.positions_x.ensureTotalCapacity(g.genAlloc, (count / CORDS_PER_LINE + 1) * CORDS_PER_LINE);
		result.positions_x.items.len = count;
		errdefer result.positions_x.deinit(g.genAlloc);

		try result.positions_y.ensureTotalCapacity(g.genAlloc, (count / CORDS_PER_LINE + 1) * CORDS_PER_LINE);
		result.positions_y.items.len = count;

		return result;
	}

	fn deinit(self: *ParticleArchetype) void {
		self.positions_x.deinit(g.genAlloc);
		self.positions_y.deinit(g.genAlloc);
	}
};

pub const ParticleEngine = struct {
	width: u16,
	height: u16,
	fps: u16,
	lastFrame: std.Io.Timestamp,
	archetypes: std.ArrayList(ParticleArchetype),
	frameBuffer: std.ArrayList(u8),




	pub fn init() !ParticleEngine {
		return .{
			.width = 0,
			.height = 0,
			.fps = 30,
			.lastFrame = std.Io.Clock.awake.now(g.io),
			.archetypes = .empty,
			.frameBuffer = .empty,
		};
	}

	pub fn deinit(self: *ParticleEngine) void {
		for (self.archetypes.items) |*i| {
			i.deinit();
		}

		self.archetypes.deinit(g.genAlloc);
		self.frameBuffer.deinit(g.genAlloc);
	}

	pub fn waitForFrameDelay(self: *ParticleEngine) !void {
		const now = std.Io.Clock.awake.now(g.io);
		const elapsed = self.lastFrame.durationTo(now).toNanoseconds();
		if (@as(u32, 1_000_000_000) / self.fps > elapsed) {
			try std.Io.sleep(g.io, .fromNanoseconds(@as(u32, 1_000_000_000) / self.fps - elapsed), .awake);
		}
		self.lastFrame = std.Io.Clock.awake.now(g.io);
	}

	pub fn resizeImage(self: *ParticleEngine, width: u16, height: u16) !void {
		self.width = width;
		self.height = height;

		var avxRng: ar.AVX2_PRNG_Generator = .init();

		for (self.archetypes.items) |*arche| {
			const xs = arche.positions_x.items;
			const ys = arche.positions_y.items;

			var offset: usize = 0;
			while (offset < xs.len) : (offset += CORDS_PER_LINE) {

				const xP: [*]align(32) u16 = @alignCast(xs.ptr + offset);
				const yP: [*]align(32) u16 = @alignCast(ys.ptr + offset);

				@as(*align(32) @Vector(16, u16), @ptrCast(xP)).* = avxRng.newRanged32(width);
				@as(*align(32) @Vector(16, u16), @ptrCast(yP)).* = avxRng.newRanged32(height);
			}
		}

		const buffer_size = width * height;
		try self.frameBuffer.ensureTotalCapacity(g.genAlloc, (buffer_size / CORDS_PER_LINE + 1) * CORDS_PER_LINE);
		self.frameBuffer.items.len = buffer_size;
		@memset(self.frameBuffer.items, ' ');
	}

	pub fn addArchetype(self: *ParticleEngine, char: u8, count: u32, gravity: u16) !void {
		try self.archetypes.append(g.genAlloc, try .init(char, count, gravity));
	}

	pub fn tick(self: *ParticleEngine) void {
		var avxRng: ar.AVX2_PRNG_Generator = .init();

		const heightV: @Vector(16, u16) = @splat(self.height);
		const widthV: @Vector(8, u32) = @splat(self.width);

		@memset(self.frameBuffer.items, ' ');

		for (self.archetypes.items) |*arche| {
			const gravityV: @Vector(16, u16) = @splat(arche.gravity);
			const particle_count = arche.positions_x.items.len;

			const xs = arche.positions_x.items;
			const ys = arche.positions_y.items;

			var offset: usize = 0;
			outer: while (offset < xs.len) {
				const xP: [*]align(32) u16 = @alignCast(xs.ptr + offset);
				const yP: [*]align(32) u16 = @alignCast(ys.ptr + offset);

				var xV = @as(*align(32) const @Vector(16, u16), @ptrCast(xP)).*;
				var yV = @as(*align(32) const @Vector(16, u16), @ptrCast(yP)).*;

				yV +%= gravityV;
				const inside = yV < heightV;

				if (@reduce(.Or, !inside)) {
					const newYV = avxRng.newRanged32(arche.gravity);
					const newXV = avxRng.newRanged32(self.width);

					yV = @select(u16, inside, yV, newYV);
					xV = @select(u16, inside, xV, newXV);

					@as(*align(32) @Vector(16, u16), @ptrCast(xP)).* = xV;
				}
				@as(*align(32) @Vector(16, u16), @ptrCast(yP)).* = yV;


				// Low and high 8 lanes, widened to u32 before computing y * width + x.
				const yLo: @Vector(8, u32) = @intCast(@shuffle(u16, yV, undefined, [8]i32{ 0, 1, 2, 3, 4, 5, 6, 7 }));
				const yHi: @Vector(8, u32) = @intCast(@shuffle(u16, yV, undefined, [8]i32{ 8, 9, 10, 11, 12, 13, 14, 15 }));
				const xLo: @Vector(8, u32) = @intCast(@shuffle(u16, xV, undefined, [8]i32{ 0, 1, 2, 3, 4, 5, 6, 7 }));
				const xHi: @Vector(8, u32) = @intCast(@shuffle(u16, xV, undefined, [8]i32{ 8, 9, 10, 11, 12, 13, 14, 15 }));

				var cords: [16]u32 align(32) = undefined;
				cords[0..8].* = yLo *% widthV +% xLo;
				cords[8..16].* = yHi *% widthV +% xHi;

				for (cords) |p| {
					if (offset == particle_count) break :outer;
					self.frameBuffer.items[p] = arche.char;
					offset += 1;
				}
			}
		}
	}

	pub fn display(self: *const ParticleEngine) !void {
		var offset: usize = 0;
		while (offset < self.frameBuffer.items.len) : (offset += self.width) {
			if (offset != 0) try g.cout.interface.writeByte('\n');
			try g.cout.interface.writeAll(self.frameBuffer.items[offset..(offset + self.width)]);
		}

		try g.cout.interface.flush();
	}
};
