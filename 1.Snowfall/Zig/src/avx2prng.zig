const g = @import("globals.zig");



/// AVX2 optimized PRNG.
///
/// The implementation is based on Xorshift random generator
/// with rounding done by cool trick that I've found at
/// [stackoverflow](https://stackoverflow.com/a/70565649)
pub const AVX2_PRNG_Generator = struct {
	seed: @Vector(8, u32),



	pub fn init() AVX2_PRNG_Generator {
		var lanes: @Vector(8, u32) = undefined;
		const rng = g.randomSource.interface();

		inline for (0..8) |i| {
			lanes[i] = rng.int(u32);
		}
		return .{ .seed = @bitCast(lanes) };
	}

	pub fn newRanged16Bit(self: *AVX2_PRNG_Generator, max: u32) @Vector(16, u16) {
		const left: @Vector(8, u16) = @intCast(self.newRanged32Bit(max));
		const right: @Vector(8, u16) = @intCast(self.newRanged32Bit(max));

		const mask = @Vector(16, i32){ 0, 1, 2, 3, -1, -2, -3, -4, 4, 5, 6, 7, -5, -6, -7, -8 };
		return @shuffle(u16, left, right, mask);
	}

	pub fn newRanged32Bit(self: *AVX2_PRNG_Generator, max: u32) @Vector(8, u32) {
		const s13: @Vector(8, u5) = @splat(13);
		const s7: @Vector(8, u5) = @splat(7);
		const s17: @Vector(8, u5) = @splat(17);

		self.seed ^= self.seed << s13;
		self.seed ^= self.seed >> s7;
		self.seed ^= self.seed << s17;

		const mantissa_mask: @Vector(8, u32) = @splat(0x7FFFFF);
		const one_bits: @Vector(8, u32) = @splat(0x3F800000);
		const mantissa = (self.seed & mantissa_mask) | one_bits;

		const one: @Vector(8, f32) = @splat(1.0);
		const rf: @Vector(8, f32) = @splat(@as(f32, @floatFromInt(max)));
		const val: @Vector(8, f32) = (@as(@Vector(8, f32), @bitCast(mantissa)) - one) * rf;

		return @intFromFloat(val);
	}
};

