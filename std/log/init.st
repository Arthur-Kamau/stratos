// Log module - Structured logging
// Inspired by Go's slog and structured logging libraries

package log;

use time;
use strings;
use io;

// ============================================================================
// Types
// ============================================================================

enum LogLevel {
    DEBUG,
    INFO,
    WARN,
    ERROR,
    FATAL
}

enum LogFormat {
    TEXT,
    JSON
}

class Logger {
    var level: LogLevel;
    var format: LogFormat;
    var fields: Map<string, any>;

    constructor(level: LogLevel, format: LogFormat, fields: Map<string, any>) {
        this.level = level;
        this.format = format;
        this.fields = fields;
    }

    pub fn debug(message: string, fields: Map<string, any>) void {
        debugWith(message, mergeFields(this.fields, fields));
    }
    
    pub fn info(message: string, fields: Map<string, any>) void {
        infoWith(message, mergeFields(this.fields, fields));
    }
    
    pub fn warn(message: string, fields: Map<string, any>) void {
        warnWith(message, mergeFields(this.fields, fields));
    }
    
    pub fn error(message: string, fields: Map<string, any>) void {
        errorWith(message, mergeFields(this.fields, fields));
    }
    
    pub fn fatal(message: string, fields: Map<string, any>) void {
        fatalWith(message, mergeFields(this.fields, fields));
    }

    pub fn with(fields: Map<string, any>) Logger {
        // The new logger carries this logger's fields plus the given ones;
        // a key present in both takes the new value.
        return Logger(this.level, this.format, mergeFields(this.fields, fields));
    }
}

// ============================================================================
// Native function declarations
// ============================================================================

// Global logging functions
fn debug(message: string) void;
fn info(message: string) void;
fn warn(message: string) void;
fn error(message: string) void;
fn fatal(message: string) void;


fn setLevel(level: LogLevel) void;
fn setFormat(format: LogFormat) void;

// Output configuration
// fn setOutput(writer: Writer) void; // Writer not defined
fn setFile(path: string) Result<void, Error>; 

// ============================================================================
// Pure Stratos implementations
// ============================================================================

// Logger creation
fn newLogger(level: LogLevel, format: LogFormat) Logger {
    val noFields: Map<string, any> = {};
    return Logger(level, format, noFields);
}

// Returns a new map holding every entry of base, then every entry of extra
// (extra wins when a key is in both). Neither argument is modified.
fn mergeFields(base: Map<string, any>, extra: Map<string, any>) Map<string, any> {
    var merged: Map<string, any> = {};
    for key in base.keys() {
        merged.put(key, base.get(key));
    }
    for key in extra.keys() {
        merged.put(key, extra.get(key));
    }
    return merged;
}

// Structured logging wrappers
fn debugWith(message: string, fields: Map<string, any>) void {
    debug(message + formatFields(fields));
}

fn infoWith(message: string, fields: Map<string, any>) void {
    info(message + formatFields(fields));
}

fn warnWith(message: string, fields: Map<string, any>) void {
    warn(message + formatFields(fields));
}

fn errorWith(message: string, fields: Map<string, any>) void {
    error(message + formatFields(fields));
}

fn fatalWith(message: string, fields: Map<string, any>) void {
    fatal(message + formatFields(fields));
}

fn formatFields(fields: Map<string, any>) string {
    if (fields.length == 0) {
        return "";
    }
    // Placeholder for field formatting
    return " [fields]";
}

// Default logger instance
var defaultLogger = newLogger(LogLevel.INFO, LogFormat.TEXT);

// Convenient logging with format
fn infof(format: string, args: Array<any>) void {
    val message = sprintf(format, args);
    info(message);
}

fn debugf(format: string, args: Array<any>) void {
    val message = sprintf(format, args);
    debug(message);
}

fn warnf(format: string, args: Array<any>) void {
    val message = sprintf(format, args);
    warn(message);
}

fn errorf(format: string, args: Array<any>) void {
    val message = sprintf(format, args);
    error(message);
}

// Create logger with context
fn withContext(fields: Map<string, any>) Logger {
    return defaultLogger.with(fields);
}

// LogTimer for performance logging
class LogTimer {
    var name: string;
    var startTime: int;

    constructor(timerName: string) {
        this.name = timerName;
        // time.now() returns Time object in std/time definition.
        // We assume std/time matches the native implementation or runtime behavior.
        this.startTime = time.now().unix();
    }

    pub fn elapsed() int {
        return time.now().unix() - this.startTime;
    }

    pub fn printLog() void {
        val elapsed = this.elapsed();
        info("LogTimer completed: " + this.name + " elapsed_ms: " + elapsed);
    }
}

fn startTimer(name: string) LogTimer {
    return LogTimer(name);
}

// Log middleware for functions
fn logFunction(name: string, callback: Function) any {
    return () => {
        info("Function called: " + name);
        val timer = startTimer(name);
        val result = callback();
        timer.printLog();
        return result;
    };
}