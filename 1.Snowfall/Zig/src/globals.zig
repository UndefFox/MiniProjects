const std = @import("std");



pub var io: std.Io = undefined;
pub var genAlloc: std.mem.Allocator = undefined;
pub var arnAlloc: std.mem.Allocator = undefined;
pub var randomSource: std.Random.IoSource = undefined;

var outputBuff: [4096]u8 = undefined;
pub var cout: std.Io.File.Writer = undefined;

pub fn init(context: std.process.Init) void {
	io = context.io;
	genAlloc = context.gpa;
	arnAlloc = context.arena.allocator();
	randomSource = .{ .io = context.io };

	cout = std.Io.File.stdout().writer(context.io, &outputBuff);
}
