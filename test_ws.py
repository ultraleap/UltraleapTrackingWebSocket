import asyncio
import websockets
import json

async def receive_one_frame():
    async with websockets.connect("ws://localhost:6437/v6.json") as websocket:
        # First message is the version
        version_msg = await websocket.recv()
        print("Received:", version_msg)
        
        # We need to send {"focused":true} to start receiving frames
        await websocket.send(json.dumps({"focused": True}))
        
        # Receive the first tracking frame
        frame_msg = await websocket.recv()
        print("\nPayload sent by simulator:")
        print(frame_msg)

asyncio.run(receive_one_frame())