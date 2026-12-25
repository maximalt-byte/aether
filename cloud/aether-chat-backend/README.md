# Aether Chat Cloud Relay

This service accepts outbound TLS WebSocket connections from the T-Display P4 and
relays paired phone messages. It does not open any inbound port on the P4,
requires no router configuration, and has no always-on home computer dependency.

## Render free-tier deployment

1. Create a Render Web Service from this repository/directory.
2. Select Docker and set the root directory to `cloud/aether-chat-backend`.
3. Use `free` instance type.
4. Set health check path to `/health`.
5. Copy the assigned HTTPS hostname.

Configure the P4 with `wss://<hostname>/v1/ws` through the build setting
`CONFIG_AETHER_WEBCHAT_CLOUD_URL`.
