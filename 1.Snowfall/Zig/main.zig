const std = @import("std");

const g = @import("globals.zig");
const p = @import("params.zig");
const pe = @import("particleengine.zig");

const ar = @import("avx2prng.zig");



pub const ANSICodes = struct {
	pub const RETURN_TO_TOP_LEFT = "\x1b[H";
	pub const CLEAR_TERMINAL = "\x1b[2J";
	pub const HIDE_CURSOR = "\x1b[?25l";
	pub const SHOW_CURSOR = "\x1b[?25h";
};

const HELP_TEXT =
\\usage: snowfall [hps:c:g:f:]
\\
\\Parameters:
\\    -p     Creates new particle with default values
\\
\\    -s     Changes symbol of the last particle
\\    -c     Changes amount of the last particle
\\    -g     Changes gravity (rows per frame) of the last particle
\\
\\    -f     Sets fps for the animation.
\\
\\Example: snowfall -p -s '*' -c 200 -g 2 -p -s '#' -c 100 -g 3 -f 12
\\
;

fn showHelp() !void {
	try g.cout.interface.writeAll(HELP_TEXT);
	try g.cout.interface.flush();
}


pub fn main(init: std.process.Init) !void {
	g.init(init);

	run(init) catch |err| {
		switch (err) {
			error.InvalidInputFormat => return,
			else => return err,
		}
	};
}


var interrupted = std.atomic.Value(bool).init(false);
var screenSizeChanged = std.atomic.Value(bool).init(false);

fn onSignal(sig: std.posix.SIG) callconv(.c) void {
	switch (sig) {
		.INT => interrupted.store(true, .release),
		.WINCH => screenSizeChanged.store(true, .release),
		else => {},
	}
}


pub const TermSize = struct { cols: u16, rows: u16 };

pub fn getTerminalSize() !TermSize {
	var ws: std.posix.winsize = undefined;
	const fd = std.posix.STDOUT_FILENO;
	const rc = std.posix.system.ioctl(fd, std.posix.T.IOCGWINSZ, @intFromPtr(&ws));
	if (std.posix.errno(rc) != .SUCCESS) return error.NotATerminal;
	return .{ .cols = ws.col, .rows = ws.row };
}

fn run(init: std.process.Init) !void {
	var params = try p.Params.parse(init.minimal.args);
	defer params.deinit();

	if (params.needsHelp) {
		try showHelp();
		return;
	}

	const act: std.posix.Sigaction = .{
		.handler = .{ .handler = onSignal },
		.mask = std.posix.sigemptyset(),
		.flags = 0,
	};
	std.posix.sigaction(.INT, &act, null);
	std.posix.sigaction(.WINCH, &act, null);

	var particleEngine: pe.ParticleEngine = try .init();
	defer particleEngine.deinit();

	for (params.particles.items) |particle| {
		try particleEngine.addArchetype(particle.char, particle.count, particle.gravity);
	}

	particleEngine.fps = params.fps;


	var dims = try getTerminalSize();
	try particleEngine.resizeImage(dims.cols, dims.rows);

	try g.cout.interface.writeAll(ANSICodes.HIDE_CURSOR);

	while (!interrupted.load(.acquire)) {
		particleEngine.tick();
		try particleEngine.display();
		try particleEngine.waitForFrameDelay();
		try g.cout.interface.writeAll(ANSICodes.RETURN_TO_TOP_LEFT);

		if (screenSizeChanged.swap(false, .acq_rel)) {
			dims = try getTerminalSize();
			try particleEngine.resizeImage(dims.cols, dims.rows);
		}
	}

	try g.cout.interface.writeAll(ANSICodes.SHOW_CURSOR);
	try g.cout.interface.writeAll(ANSICodes.CLEAR_TERMINAL);
	try g.cout.interface.writeAll("Snowfall is over :(\n");
	try g.cout.interface.flush();
}

