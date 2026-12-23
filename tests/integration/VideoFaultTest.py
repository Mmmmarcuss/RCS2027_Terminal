"""Local UDP fault injection. Arguments: VideoUdpTest.exe and raw HEVC sample."""
import json, random, socket, struct, subprocess, sys, time
from pathlib import Path

exe, sample = sys.argv[1:3]
data = Path(sample).read_bytes()
packets = json.loads(subprocess.check_output([
    "ffprobe", "-v", "error", "-show_entries", "packet=size,pos", "-of", "json", sample
]))["packets"]
frames = [data[int(p["pos"]):int(p["pos"])+int(p["size"])] for p in packets]
assert len(frames) >= 180
rng = random.Random(42)
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.connect(("127.0.0.1", 43334))
probe = subprocess.Popen([exe, "--probe"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                         stderr=subprocess.DEVNULL, text=True)

def snapshot():
    probe.stdin.write("sample\n")
    probe.stdin.flush()
    return list(map(float, probe.stdout.readline().split()))

def stream(mode, count, first=0):
    before = snapshot()
    start = time.monotonic()
    sent = lost = duplicate = 0
    for i in range(count):
        frame = frames[i % len(frames)]
        parts = [struct.pack(">HHI", (first+i)%65536, j+int(mode=="one"), len(frame))
                 + frame[k:k+1392] for j,k in enumerate(range(0,len(frame),1392))]
        if mode in ("shuffle","combined"):
            rng.shuffle(parts)
        if mode in ("duplicate","combined"):
            parts.insert(0,parts[0])
            duplicate += 1
            time.sleep(rng.random()*0.008)
        if mode=="bad" and i<30:
            sock.send(b"bad")
        for part in parts:
            if mode=="loss" and i>10 and rng.random()<0.03:
                lost += 1
                continue
            sock.send(part)
            sent += 1
        time.sleep(max(0,start+(i+1)/60-time.monotonic()))
        if i%300==299:
            print(mode,i+1,snapshot())
    time.sleep(.12)
    after = snapshot()
    decoded = after[0]-before[0]
    print(mode, "sent lost dup decoded status",sent,lost,duplicate,decoded,after)
    if mode!="loss":
        assert after[2] and decoded>=count*.9
    if mode=="loss":
        assert lost and after[3]>before[3]
    if mode=="bad":
        assert after[4]-before[4]>=30

try:
    snapshot()
    for mode in ("baseline","restart","one","shuffle","duplicate","wrap","combined","bad","loss"):
        stream(mode,180,65500 if mode in ("wrap","combined") else 0)
        if mode=="loss":
            stream("clean_after_loss",180,180)
        time.sleep(1.3)
        assert snapshot()[1], mode
    stream("reconnect",int(sys.argv[3]) if len(sys.argv)>3 else 3600)
finally:
    probe.stdin.close()
    probe.wait(timeout=5)
    sock.close()
    assert probe.returncode==0
