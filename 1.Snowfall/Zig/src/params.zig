const std = @import("std");

const g = @import("globals.zig");



pub const ParticleType = struct {
	char: u8,
	gravity: u16,
	count: u32,



	fn default() ParticleType {
		return .{
			.char = '*',
			.gravity = 2,
			.count = 100
		};
	}
};

pub const Params = struct {
	needsHelp: bool,
	fps: u16,
	particles: std.ArrayList(ParticleType),



	fn parseU32(text: []const u8) !u32 {
		return std.fmt.parseInt(u32, text, 10) catch |err| switch (err) {
			error.InvalidCharacter, error.Overflow => {
				std.log.err("Can't parse to unsigned integer: {s}", .{text});
				return error.InvalidInputFormat;
			},
		};
	}

	pub fn parse(args: std.process.Args) !Params {
		var argIter = try args.iterateAllocator(g.genAlloc);
		defer argIter.deinit();

		_ = argIter.next(); // Skip executable name

		var params: Params = .{
			.needsHelp = false,
			.fps = 30,
			.particles = .empty
		};
		errdefer params.deinit();

		var particleType: ParticleType = .default();

		var split: bool = false;
		var flag: u8 = undefined;
		var value: []const u8 = undefined;
		while (argIter.next()) |arg| {
			if (split) {
				value = arg;
				split = false;
			}
			else {
				if (arg.len <= 1 or arg[0] != '-') {
					std.log.err("Bad input param: {s}.", .{arg});
					return error.InvalidInputFormat;
				}

				flag = arg[1];
				switch (flag) {
					'h', 'p' => {
						if (arg.len != 2) {
							std.log.err("This flag doesn't take values: -{c}.", .{flag});
							return error.InvalidInputFormat;
						}
					},
					'f', 's', 'c', 'g' => {
						if (arg.len == 2) {
							split = true;
							continue;
						}
						value = arg[2..];
					},
					else => {
						std.log.err("Unknown flag: -{c}.", .{flag});
						return error.InvalidInputFormat;
					},
				}
			}

			switch (flag) {
				'h' => params.needsHelp = true,
				'f' => {
					const fps = try parseU32(value);

					if (fps == 0 or fps >= 500) {
						std.log.err("Fps must be within 0..500", .{});
						return error.InvalidInputFormat;
					}

					params.fps = std.math.cast(u16, try parseU32(value)) orelse unreachable;
				},
				's' => {
					if (value.len != 1) {
						std.log.err("-s flag takes only a single char: {s}.", .{value});
						return error.InvalidInputFormat;
					}
					else if (value[0] > 127) {
						std.log.err("-s flag takes only ASCII characters: {s}.", .{value});
						return error.InvalidInputFormat;
					}
					particleType.char = value[0];
				},
				'c' => {
					particleType.count = try parseU32(value);

					if (particleType.count == 0) {
						std.log.err("Particle count can't be 0", .{});
						return error.InvalidInputFormat;
					}
				},
				'g' => {
					particleType.gravity = std.math.cast(u16, try parseU32(value)) orelse {
						std.log.err("Particle gravity can't be more than {d}", .{std.math.maxInt(u16)});
						return error.InvalidInputFormat;
					};
				},
				'p' => {
					try params.particles.append(g.genAlloc, particleType);
					particleType = .default();
				},
				else => unreachable
			}
		}

		try params.particles.append(g.genAlloc, particleType);

		if (split) {
			std.log.err("Missing value parameter.", .{});
			return error.InvalidInputFormat;
		}

		return params;
	}

	pub fn deinit(self: *Params) void {
		self.particles.deinit(g.genAlloc);
	}
};
