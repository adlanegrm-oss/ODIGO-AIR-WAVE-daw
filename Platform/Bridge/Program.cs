using Microsoft.AspNetCore.SignalR;
var builder = WebApplication.CreateBuilder(args);

builder.Services.AddSignalR();
builder.Services.AddSingleton<StudioState>();

var app = builder.Build();

app.MapGet("/", () => Results.Ok(new
{
    product = "ODIGO WAVES ART",
    service = "Secure Bridge",
    status = "running",
    version = "0.1.0"
}));

app.MapGet("/api/v1/health", () => Results.Ok(new
{
    status = "healthy",
    service = "odigo-bridge",
    timestamp = DateTimeOffset.UtcNow
}));

app.MapGet("/api/v1/capabilities", () => Results.Ok(new
{
    protocolVersion = "1.0",
    audioEngine = "not-connected",
    features = new
    {
        projects = false,
        multitrack = false,
        vst3Hosting = false,
        midi = false,
        mixer = false,
        mastering = false,
        realtimeControl = true
    },
    note = "Audio engine integration is the next development phase."
}));

app.MapGet("/api/v1/studio", (StudioState state) => Results.Ok(new
{
    connected = state.EngineConnected,
    studioName = "ODIGO WINDOWS STUDIO",
    platform = "windows"
}));

app.MapHub<OdigoHub>("/hub/odigo");

app.Run("http://127.0.0.1:47821");

public sealed class StudioState
{
    public bool EngineConnected { get; set; } = false;
}

public sealed class OdigoHub : Hub
{
    public override async Task OnConnectedAsync()
    {
        await Clients.Caller.SendAsync("BridgeConnected", new
        {
            service = "ODIGO WAVES ART",
            message = "Bridge connection established",
            timestamp = DateTimeOffset.UtcNow
        });

        await base.OnConnectedAsync();
    }

    public async Task Ping()
    {
        await Clients.Caller.SendAsync("Pong", DateTimeOffset.UtcNow);
    }
}

