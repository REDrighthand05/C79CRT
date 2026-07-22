using System.Buffers.Binary;
using System.IO.Pipes;
using System.Text;

const uint Magic = 0x33545243;
const ushort Version = 3;
const int HeaderSize = 36;

static byte[] Encode(ushort type, string text = "", uint requestId = 0,
    uint flags = 0, byte color = 1, byte severity = 0,
    uint valueA = 0, uint valueB = 0)
{
    byte[] payload = Encoding.ASCII.GetBytes(text);
    if (payload.Length > 512) throw new ArgumentOutOfRangeException(nameof(text));
    byte[] data = new byte[HeaderSize + payload.Length];
    BinaryPrimitives.WriteUInt32LittleEndian(data.AsSpan(0), Magic);
    BinaryPrimitives.WriteUInt16LittleEndian(data.AsSpan(4), Version);
    BinaryPrimitives.WriteUInt16LittleEndian(data.AsSpan(6), type);
    BinaryPrimitives.WriteUInt32LittleEndian(data.AsSpan(8), (uint)data.Length);
    BinaryPrimitives.WriteUInt32LittleEndian(data.AsSpan(12), requestId);
    BinaryPrimitives.WriteUInt32LittleEndian(data.AsSpan(16), flags);
    data[20] = color;
    data[21] = severity;
    BinaryPrimitives.WriteUInt32LittleEndian(data.AsSpan(24), valueA);
    BinaryPrimitives.WriteUInt32LittleEndian(data.AsSpan(28), valueB);
    BinaryPrimitives.WriteUInt16LittleEndian(data.AsSpan(32), (ushort)payload.Length);
    payload.CopyTo(data.AsSpan(HeaderSize));
    return data;
}

static async Task<(ushort Type, uint RequestId, string Text)> ReadAsync(
    NamedPipeClientStream pipe)
{
    byte[] header = new byte[HeaderSize];
    await pipe.ReadExactlyAsync(header);
    if (BinaryPrimitives.ReadUInt32LittleEndian(header) != Magic ||
        BinaryPrimitives.ReadUInt16LittleEndian(header.AsSpan(4)) != Version)
        throw new InvalidDataException("C79CRT Pipe v3 signature mismatch");
    int total = checked((int)BinaryPrimitives.ReadUInt32LittleEndian(header.AsSpan(8)));
    int textLength = BinaryPrimitives.ReadUInt16LittleEndian(header.AsSpan(32));
    if (total != HeaderSize + textLength || textLength > 512)
        throw new InvalidDataException("Invalid C79CRT frame length");
    byte[] payload = new byte[textLength];
    await pipe.ReadExactlyAsync(payload);
    return (
        BinaryPrimitives.ReadUInt16LittleEndian(header.AsSpan(6)),
        BinaryPrimitives.ReadUInt32LittleEndian(header.AsSpan(12)),
        Encoding.ASCII.GetString(payload)
    );
}

if (args.Contains("--self-test"))
{
    byte[] fixture = Encode(5, "hello");
    if (fixture.Length != 41 || BinaryPrimitives.ReadUInt32LittleEndian(fixture) != Magic)
        return 1;
    Console.WriteLine("PASS: C# Pipe v3 codec fixture");
    return 0;
}

using var pipe = new NamedPipeClientStream(".", "c79crt-v3",
    PipeDirection.InOut, PipeOptions.Asynchronous);
await pipe.ConnectAsync(5000);
await pipe.WriteAsync(Encode(1, "csharp-host")); // HELLO
var ready = await ReadAsync(pipe);
if (ready.Type != 2) throw new InvalidDataException("terminal did not send READY");
_ = await ReadAsync(pipe); // CAPABILITIES
await pipe.WriteAsync(Encode(9)); // SNAPSHOT_BEGIN
await pipe.WriteAsync(Encode(6, "C# HOST LINK", severity: 0)); // STATUS
await pipe.WriteAsync(Encode(7, "C# DEMO", valueA: 75, valueB: 100));
await pipe.WriteAsync(Encode(8, "C# WARNING FIXTURE", severity: 1));
await pipe.WriteAsync(Encode(10)); // SNAPSHOT_END
await pipe.WriteAsync(Encode(11, "CSHARP> ")); // PROMPT
if (args.Contains("--e2e"))
{
    await pipe.WriteAsync(Encode(3, "probe", requestId: 79)); // HEARTBEAT
    var heartbeat = await ReadAsync(pipe);
    if (heartbeat.Type != 3 || heartbeat.RequestId != 79)
        throw new InvalidDataException("Terminal heartbeat response mismatch");
    await pipe.WriteAsync(Encode(17, "e2e complete", requestId: 80)); // CLOSE
    var closed = await ReadAsync(pipe);
    if (closed.Type != 17 || closed.RequestId != 80)
        throw new InvalidDataException("Terminal close acknowledgement mismatch");
    Console.WriteLine("PASS: C# Pipe v3 live end-to-end");
    return 0;
}
Console.WriteLine("Connected. Commands typed in C79CRT are returned as type 12 frames.");
while (true)
{
    var message = await ReadAsync(pipe);
    if (message.Type == 12)
    {
        Console.WriteLine($"COMMAND #{message.RequestId}: {message.Text}");
        break;
    }
}
return 0;
