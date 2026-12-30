const express = require('express');
const { spawn } = require('child_process');
const fs = require('fs');
const path = require('path');

const app = express();
app.use(express.urlencoded({ extended: true }));
app.use(express.static(path.join(__dirname, 'front')));

const internalInterfaceDir = path.resolve(__dirname, '..', 'internal_interface');
const treeFile = path.join(internalInterfaceDir, 'tree.json');
const rb = spawn(path.join(internalInterfaceDir, 'internal_demo.exe'), [], {
    cwd: internalInterfaceDir,
    stdio: ['pipe', 'pipe', 'pipe'],
});

let latestTree = { root: null };
let processError = null;
const commandQueue = [];
let processingQueue = false;

rb.stdout.on('data', chunk => {
    const message = chunk.toString().trim();
    if (message) console.log('[red_black_tree]', message);
});

rb.stderr.on('data', chunk => {
    console.error('[red_black_tree]', chunk.toString().trim());
});

rb.on('error', error => {
    processError = new Error(`无法启动红黑树程序：${error.message}`);
    rejectQueuedCommands(processError);
});

rb.on('exit', (code, signal) => {
    if (!processError) {
        processError = new Error(
            `红黑树程序已退出（${signal ? `信号 ${signal}` : `代码 ${code}`}）`
        );
        rejectQueuedCommands(processError);
    }
});

function rejectQueuedCommands(error) {
    while (commandQueue.length) {
        commandQueue.shift().reject(error);
    }
}

function delay(milliseconds) {
    return new Promise(resolve => setTimeout(resolve, milliseconds));
}

async function executeCommand(command) {
    if (processError) throw processError;

    let previousStamp = null;
    try {
        const stat = await fs.promises.stat(treeFile, { bigint: true });
        previousStamp = `${stat.mtimeNs}:${stat.ctimeNs}`;
    } catch (error) {
        if (error.code !== 'ENOENT') throw error;
    }

    await new Promise((resolve, reject) => {
        rb.stdin.write(`${command}\n`, error => {
            if (error) reject(error);
            else resolve();
        });
    });

    const deadline = Date.now() + 10000;
    let processedLines = 0;
    const steps = [];

    while (Date.now() < deadline) {
        if (processError) throw processError;
        await delay(20);

        let stat;
        try {
            stat = await fs.promises.stat(treeFile, { bigint: true });
        } catch (error) {
            if (error.code === 'ENOENT') continue;
            throw error;
        }

        const stamp = `${stat.mtimeNs}:${stat.ctimeNs}`;
        if (stamp === previousStamp) continue;
        previousStamp = stamp;

        const contents = await fs.promises.readFile(treeFile, 'utf8');
        const lines = contents.split(/\r?\n/);
        lines.pop();

        while (processedLines < lines.length) {
            const line = lines[processedLines++];
            if (!line.trim()) continue;

            let event;
            try {
                event = JSON.parse(line);
            } catch (error) {
                throw new Error(`红黑树程序写入了无效 JSON：${error.message}`);
            }

            if (event.type === 'step') {
                steps.push({ root: event.root });
            } else if (event.type === 'done') {
                latestTree = { root: event.root };
                return { steps, final: latestTree };
            }
        }
    }

    throw new Error('等待红黑树程序写入 tree.json 超时');
}

function sendCommand(command) {
    return new Promise((resolve, reject) => {
        commandQueue.push({ command, resolve, reject });
        processCommandQueue();
    });
}

async function processCommandQueue() {
    if (processingQueue) return;
    processingQueue = true;

    while (commandQueue.length) {
        const job = commandQueue.shift();
        try {
            job.resolve(await executeCommand(job.command));
        } catch (error) {
            job.reject(error);
        }
    }

    processingQueue = false;
}

function parseKey(req, res) {
    const value = typeof req.body.key === 'string' ? req.body.key.trim() : '';
    if (!/^-?\d+$/.test(value)) {
        res.status(400).send('key 必须是整数');
        return null;
    }

    const key = Number(value);
    if (!Number.isSafeInteger(key) || key < -2147483648 || key > 2147483647) {
        res.status(400).send('key 必须是 32 位整数');
        return null;
    }
    return key;
}

app.get('/tree', (req, res) => {
    res.json(latestTree);
});

app.post('/insert', async (req, res) => {
    const key = parseKey(req, res);
    if (key === null) return;

    try {
        res.json(await sendCommand(`insert ${key}`));
    } catch (error) {
        console.error('插入红黑树节点失败：', error);
        res.status(502).send(`红黑树程序操作失败：${error.message}`);
    }
});

app.post('/delete', async (req, res) => {
    const key = parseKey(req, res);
    if (key === null) return;

    try {
        res.json(await sendCommand(`erase ${key}`));
    } catch (error) {
        console.error('删除红黑树节点失败：', error);
        res.status(502).send(`红黑树程序操作失败：${error.message}`);
    }
});

app.listen(3000, () => console.log('▶ http://localhost:3000'));
