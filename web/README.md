# Cyber Tank Web

在项目根目录运行，已有密钥不会被覆盖：

```sh
umask 077
test -s web/.env.admin || openssl rand -hex 24 > web/.env.admin
test -s web/.env.setup || openssl rand -hex 10 > web/.env.setup
export TANK_ADMIN="$(cat web/.env.admin)"
export TANK_SETUP_PASSWORD="$(cat web/.env.setup)"
# 远程管理另需设置 TANK_WSS=wss://实际域名/device/ws 并导出
uv run web/server.py
```

在支持 Web Bluetooth 的 Chrome 或 Edge 中访问 `http://127.0.0.1:8787/setup`。其他主机访问需通过 HTTPS 反向代理，手机上的 127.0.0.1 不是电脑。`/` 是管理页。配网密码仅用于 `POST /api/setup`，不授予管理权限；若未设置则回退到管理员密钥。生产环境请分开设置并在代理限制登录频率。密钥文件不要对外提供。

上电后持续广播，选择 `CyberTank-xxxx`，按系统提示输入鱼缸屏幕上的临时配对码。无需按键。网页密码保护网页流程；固件独立要求经过身份验证和加密的 BLE 连接。仅连接一个客户端，断开后恢复广播。Wi-Fi 信息不经过服务器。

每次可写入 1–3 个名称不同的 2.4 GHz 网络，整表替换，不回读密码。开机和掉线重连时从首选网络开始，每个网络最多尝试 18 秒；Wi-Fi 连接成功即停止切换（不以云端是否在线为准）。全部失败后等待约 15 秒再从头尝试。旧版单网络记录和管理绑定可继续使用。

单网络仍发送顶层 `ssid`、`pass`。多个网络时，网页先向写入特征发送 `CAPS`，读取状态 `WIFI3` 后才申请绑定并写入有序的 `networks: [{ssid, pass}, ...]`，旧固件需升级后才能保存备用网络。

蓝牙服务 UUID 为 `f29c0001-6148-42a7-a3a1-4f6b6274b630`，状态和写入特征分别将首段改为 `f29c0002`、`f29c0003`。读取设备 ID 后，带响应写入 `START`，确认 `READY`；逐包写入 `+` 加最多 19 字节 UTF-8 JSON 片段（总计不超过 1024 字节），以 `END` 结束。等待 `BUSY` 变成 `SAVED` 或 `ERROR`。保存成功后设备重启；仅 Wi-Fi 模式不验证上线。

未配置 TANK_WSS 时仅更新 Wi-Fi 并保留已有绑定。启用远程管理需要 HTTPS/WSS 代理转发到 8787，设备信任 ISRG X1/X2。绑定时用管理员密钥申请独立凭证，首次激活限 10 分钟；页面等待对应绑定代次上线。服务端使用单进程，保留 `web/tank.sqlite`。
