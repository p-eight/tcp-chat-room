# TCP Client Implementation - SOLID Principles Architecture

## Overview

This TCP client implementation demonstrates best practices in software design, following SOLID principles, maintaining low coupling, and achieving high cohesion. The architecture is modular, testable, and extensible.

## Architecture Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                      Application Layer                       │
│                         (main.cpp)                           │
└───────────────────────────┬─────────────────────────────────┘
                            │ Uses
                            ▼
┌─────────────────────────────────────────────────────────────┐
│                   TCPClientTransport                         │
│  - Manages connection lifecycle                              │
│  - Coordinates sessions                                      │
│  - Implements IClientTransport                               │
└───────────┬─────────────────────────┬───────────────────────┘
            │ Creates                 │ Uses
            ▼                         ▼
┌───────────────────────┐   ┌─────────────────────────────────┐
│   ClientSession       │   │  IClientEventHandler             │
│  - Session lifecycle  │   │  (SimpleClientEventHandler)      │
│  - Async read loop    │   │  - Event notifications           │
│  - Implements ISession│   └─────────────────────────────────┘
└───────┬───────────────┘
        │ Uses
        ▼
┌───────────────────────┐   ┌─────────────────────────────────┐
│  TCPDataChannel       │   │  TCPClientSessionInfo            │
│  - Socket I/O         │   │  - Session metadata              │
│  - Read/Write data    │   │  - Endpoint info                 │
│  - Implements         │   │  - Implements ISessionInfo       │
│    IDataChannel       │   └─────────────────────────────────┘
└───────────────────────┘
```

## SOLID Principles Applied

### 1. Single Responsibility Principle (SRP)
Each class has one clear responsibility:

- **TCPClientTransport**: Connection lifecycle management
- **ClientSession**: Session state and lifecycle management
- **TCPDataChannel**: Low-level socket I/O operations
- **TCPClientSessionInfo**: Session metadata storage
- **SimpleClientEventHandler**: Event handling and notifications

### 2. Open/Closed Principle (OCP)
- All components implement interfaces, allowing extension without modification
- New transport types (WebSocket, UDP) can be added without changing existing code
- Event handlers can be swapped or extended without modifying transport logic

### 3. Liskov Substitution Principle (LSP)
- All implementations can be substituted for their interfaces
- `TCPClientTransport` can be replaced with any `IClientTransport` implementation
- `TCPDataChannel` can be replaced with any `IDataChannel` implementation

### 4. Interface Segregation Principle (ISP)
- Separate, focused interfaces:
  - `ITransport` (base transport operations)
  - `IClientTransport` (client-specific operations)
  - `IDataChannel` (data I/O operations)
  - `ISession` (session management)
  - `ISessionInfo` (session metadata)
  - `IClientEventHandler` (client event notifications)

### 5. Dependency Inversion Principle (DIP)
- All components depend on abstractions (interfaces), not concrete implementations
- Dependencies are injected:
  - Logger injected into all components
  - Event handler injected into transport
  - io_context injected into transport

## Low Coupling & High Cohesion

### Low Coupling
- Components communicate through well-defined interfaces
- No direct dependencies between concrete classes
- Easy to test components in isolation
- Easy to replace implementations

### High Cohesion
- Each class has a focused, single purpose
- All methods in a class relate to its core responsibility
- Clear separation of concerns

## Component Details

### TCPClientTransport
**Responsibility**: Manage TCP client connection lifecycle

**Key Features**:
- Async connection/disconnection using ASIO coroutines
- Session coordination
- Event handler integration
- Thread-safe state management

**Dependencies**:
- `ILogger` (injected)
- `IClientEventHandler` (injected)
- `asio::io_context` (injected)

### ClientSession
**Responsibility**: Manage session lifecycle and data flow

**Key Features**:
- Async read loop for continuous data reception
- Thread-safe state management
- Event notifications
- Graceful shutdown

**Dependencies**:
- `IDataChannel` (injected)
- `ISessionInfo` (injected)
- `ILogger` (injected)
- `IClientEventHandler` (injected, optional)

### TCPDataChannel
**Responsibility**: Handle low-level TCP socket I/O

**Key Features**:
- Length-prefixed message protocol (4-byte header)
- Async read/write operations
- Error handling and logging
- Graceful socket shutdown

**Dependencies**:
- `ILogger` (injected)
- `asio::ip::tcp::socket` (ownership transferred)

### TCPClientSessionInfo
**Responsibility**: Store and provide session metadata

**Key Features**:
- Endpoint information (local and remote)
- Connection and activity timestamps
- Session type identification

**Dependencies**:
- `ILogger` (injected)

### SimpleClientEventHandler
**Responsibility**: Handle and log client events

**Key Features**:
- Logs all client events
- Provides data preview in hex format
- Attempts to interpret printable messages

**Dependencies**:
- `ILogger` (injected)

## Usage Example

```cpp
#include "TCPClientTransport.hpp"
#include "SimpleClientEventHandler.hpp"
#include "spdlogger.hpp"

int main()
{
    // Create dependencies
    auto logger = std::make_shared<spdlogger>();
    asio::io_context io_context;
    
    // Create event handler
    auto event_handler = std::make_shared<SimpleClientEventHandler>(logger);
    
    // Create transport
    auto transport = std::make_shared<TCPClientTransport>(io_context, logger);
    transport->set_event_handler(event_handler);
    
    // Start and connect
    transport->start();
    
    asio::co_spawn(io_context, [&]() -> asio::awaitable<void> {
        co_await transport->connect("127.0.0.1", 8080);
        
        // Send data
        std::vector<uint8_t> data = {0x01, 0x02, 0x03};
        co_await transport->send_to_server(data);
        
        // Disconnect
        co_await transport->disconnect();
    }, asio::detached);
    
    io_context.run();
    return 0;
}
```

## Protocol

The implementation uses a simple length-prefixed protocol:

```
┌────────────┬─────────────────────┐
│  4 bytes   │    N bytes          │
│  (length)  │    (payload)        │
└────────────┴─────────────────────┘
```

- **Length**: 32-bit unsigned integer in network byte order (big-endian)
- **Payload**: Raw message data
- **Max message size**: 10 MB (configurable)

## Thread Safety

- All state variables use `std::atomic` for thread-safe access
- ASIO coroutines provide natural synchronization
- No explicit locks required due to async design

## Error Handling

- Exceptions propagate through coroutines
- Event handler notified of errors
- Automatic disconnection on fatal errors
- Graceful shutdown on connection loss

## Testing Strategy

The architecture supports easy testing:

1. **Unit Tests**: Test each component with mock interfaces
2. **Integration Tests**: Test component interactions
3. **End-to-End Tests**: Test with real server

Example mock:
```cpp
class MockDataChannel : public IDataChannel {
    // Implement interface for testing
};
```

## Extensibility

### Adding a New Transport Type
1. Implement `IClientTransport` interface
2. Create transport-specific data channel
3. No changes to existing code required

### Adding Custom Event Handling
1. Implement `IClientEventHandler` interface
2. Inject into transport
3. Receive all client events

### Adding Protocol Support
1. Create codec implementing `ICodec` interface
2. Wrap data channel with codec
3. Transparent to transport layer

## Benefits of This Architecture

1. **Maintainability**: Clear separation of concerns
2. **Testability**: Easy to mock and test components
3. **Extensibility**: New features added without modifying existing code
4. **Reusability**: Components can be reused in different contexts
5. **Readability**: Clear interfaces and responsibilities
6. **Reliability**: Proper error handling and resource management

## Dependencies

- **ASIO**: Async I/O and coroutines
- **spdlog**: Logging (through ILogger interface)
- **C++20**: Coroutines support

## Future Enhancements

- Automatic reconnection with exponential backoff
- Connection pooling
- SSL/TLS support
- Compression support
- Message queuing and flow control
- Heartbeat/keepalive mechanism
