const form = document.querySelector('form');
const message = document.querySelector('[role=status]');
const progress = document.querySelector('progress');
const download = document.querySelector('#download');

function reset() {
    if (download.href) URL.revokeObjectURL(download.href);
    download.removeAttribute('href');
    download.hidden = progress.hidden = true;
    message.textContent = '';
}
form.onchange = reset;
form.onsubmit = event => {
    event.preventDefault();
    reset();
    let worker;
    function finish(text) {
        worker?.terminate();
        for (const field of form.elements) field.disabled = false;
        progress.hidden = true;
        message.textContent = text;
    }
    try {
        const emulator = form.elements.format.value === 'xemu';
        const bin = form.elements.bin.files[0];
        const cue = form.elements.cue.files[0];
        for (const field of form.elements) field.disabled = true;
        message.textContent = 'Starting…';
        progress.hidden = false;
        progress.value = 0;
        worker = new Worker('worker.js');
        worker.onerror = () => finish('Builder stopped. Check available memory and reload the page.');
        worker.onmessage = ({data}) => {
            if (data.error) return finish(data.error);
            if (data.output) {
                download.href = URL.createObjectURL(data.output);
                download.download = emulator ? 'OpenSpyroX-xemu.iso' : 'OpenSpyroX.zip';
                download.textContent = 'Download ' + download.download + ' (2.34 GB)';
                download.hidden = false;
                if (emulator) return finish('All four files verified. Open the ISO in xemu with Machine → Load Disc, then reset.');
                return finish('All four files verified. Extract the ZIP and copy the OpenSpyroX folder to your Xbox.');
            }
            progress.value = data.percent;
            message.textContent = data.text;
        };
        worker.postMessage({bin, cue, emulator});
    } catch (error) { finish(error.message); }
};
