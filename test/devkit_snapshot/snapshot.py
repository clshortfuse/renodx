import json, pathlib, queue, subprocess, sys, threading, time

root = pathlib.Path(sys.argv[1]).resolve(strict=True)
if not __debug__:
    raise RuntimeError('This regression fixture requires Python assertions.')
for marker in ('ready', 'capture', 'active', 'finish', 'captures', 'done'):
    if (root / f'{marker}.txt').exists():
        raise FileExistsError(f'Stale {marker}.txt: use a fresh fixture directory.')

def wait_file(path):
    end = time.monotonic() + 20
    while time.monotonic() < end:
        assert app.poll() is None, app.returncode
        if path.exists() and path.stat().st_size:
            return
        time.sleep(0.05)
    raise TimeoutError(path)

with (root / 'app.log').open('w') as app_log:
    app = subprocess.Popen([str(root / 'probe.exe')], cwd=root, stdout=app_log, stderr=app_log)
    bridge = None
    try:
        wait_file(root / 'ready.txt')
        bridge = subprocess.Popen([str(root / 'renodx-mcp-bridge.exe'), '--pipe', f'renodx-devkit-mcp-{app.pid}', '--wait-ms', '1800'], cwd=root, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        responses = queue.Queue()
        def read_responses():
            for line in bridge.stdout:
                responses.put(json.loads(line))
        threading.Thread(target=read_responses, daemon=True).start()
        def send(method, params, request_id=None):
            request = {'jsonrpc': '2.0', 'method': method, 'params': params}
            if request_id is not None:
                request['id'] = request_id
            bridge.stdin.write(json.dumps(request) + '\n')
            bridge.stdin.flush()
            if request_id is None:
                return
            while True:
                message = responses.get(timeout=10)
                if message.get('id') == request_id:
                    assert 'error' not in message, message
                    return message['result']
        send('initialize', {'protocolVersion': '2025-06-18', 'capabilities': {}, 'clientInfo': {'name': 'snapshot-probe', 'version': '1'}}, 1)
        send('notifications/initialized', {})
        def tool(name, request_id, **arguments):
            result = send('tools/call', {'name': name, 'arguments': arguments}, request_id)
            assert not result.get('isError'), result
            return result['structuredContent']
        def generation(request_id, expected, queued, active):
            state = tool('devkit_snapshot_summary', request_id)
            print(state, flush=True)
            assert (state['snapshotGeneration'],state['snapshotQueued'],state['snapshotActive']) == (expected,queued,active), state
        generation(4,0,False,False)
        print('Queue:', tool('devkit_queue_snapshot', 2), flush=True)
        generation(5,0,True,False)
        (root / 'capture.txt').touch()
        wait_file(root / 'active.txt')
        generation(6,1,False,True)
        (root / 'finish.txt').touch()
        wait_file(root / 'captures.txt')
        generation(7,1,False,False)
        expected = [int(handle, 16) for handle in (root / 'captures.txt').read_text().split()]
        draws = tool('devkit_list_draws', 3)['draws']
        actual = [int(row['copyDestinationHandle'], 16) for row in draws if 'copyDestinationHandle' in row]
        print('Expected:', [hex(handle) for handle in expected], flush=True)
        print('Captured:', [hex(handle) for handle in actual], flush=True)
        assert len(expected) == 6 and actual == expected, draws
        copies = [row for row in draws if 'copyDestinationHandle' in row]
        handles = {row[key] for row in copies for key in ('copySourceHandle', 'copyDestinationHandle')}
        assert len(handles) == 12 and tool('devkit_snapshot_summary', 14)['resourceUsageEntries'] == len(handles)
        sequences = [row['recordSequence'] for row in copies]
        assert 0 < sequences[1] < sequences[3] < sequences[2] < sequences[4] < sequences[0] < sequences[5], sequences
        submissions = [row['submissionOrder'] for row in copies]
        indices = [row['commandListDrawIndex'] for row in copies]
        print('Submission orders:', submissions, 'list indices:', indices, flush=True)
        assert 0 < submissions[0] < submissions[1] == submissions[2], submissions
        assert submissions[3:] == [0, 0, 0], submissions
        assert indices == [0, 0, 1, 0, 1, 0], indices
        queues = [row['commandQueueHandle'] for row in copies]
        lists = [int(row['commandListHandle'], 16) for row in copies]
        assert all(int(handle, 16) for handle in queues[:3]) and queues[0] != queues[1] == queues[2] and queues[3:] == [None] * 3, queues
        assert all(lists) and len(set(lists)) == 3 and lists[1] == lists[2] and lists[3:] == [lists[3]] * 3, lists
        recordings = [row['commandListRecordingId'] for row in copies]
        assert all(recordings) and len(set(recordings)) == 4, recordings
        assert recordings[1] == recordings[2] and recordings[3] == recordings[4] != recordings[5], recordings
        graph = tool('devkit_get_snapshot_graph', 15)
        expected_edges = set()
        expected_nodes = set()
        for row in draws:
            if row['commandListHandle'] and row['commandListRecordingId']:
                node = f"recording_{row['commandListHandle']}_{row['commandListRecordingId']}"
                expected_nodes.add(node)
                expected_edges.add(f"{node} --> draw_{row['index']}")
        lines = [line.strip() for line in graph['mermaid'].splitlines() if line.strip().startswith('recording_')]
        declarations = [line.split('[', 1)[0] for line in lines if '[' in line]
        assert graph['commandListNodes'] == len(expected_nodes) == len(declarations), graph
        assert set(declarations) == expected_nodes, graph
        assert {line for line in lines if ' --> ' in line} == expected_edges, graph
        for request_id, row in enumerate(copies, start=8):
            history = tool('devkit_get_resource_history', request_id, resourceHandle=row['copyDestinationHandle'])
            writes = [event for event in history['events'] if event['binding'] == 'CopyDestination']
            assert len(writes) == 1 and writes[0]['drawIndex'] == row['index'], history
            for key in ('commandListHandle', 'commandQueueHandle', 'submissionOrder', 'commandListDrawIndex', 'commandListRecordingId', 'recordSequence'):
                assert writes[0]['metadata'][key] == row[key], (key, writes[0], row)
        print('Verified two distinct submitting queues, null queues for unsubmitted rows, and three recording lists.')
        # Keep the MCP connection open while Windows terminates the host.
        (root / 'done.txt').touch()
        assert app.wait(timeout=10) == 0
        bridge.stdin.close()
        assert bridge.wait(timeout=10) == 0
        log = (root / 'ReShade.log').read_text(encoding='utf-8', errors='replace')
        assert 'renodx-devkit.addon64' in log and 'devkit::mcp(Listening' in log, log[-4000:]
        print('D3D12 copy order, GPU readback and ReShade DevKit load passed')
    finally:
        if bridge is not None and bridge.poll() is None:
            bridge.terminate()
            bridge.wait(timeout=5)
        if app.poll() is None:
            (root / 'done.txt').touch()
            try:
                app.wait(timeout=3)
            except subprocess.TimeoutExpired:
                app.terminate()
                app.wait(timeout=5)
