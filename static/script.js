let previousState = {
    slot1: null,
    slot2: null,
    vacant:2,
    message: null
};

function fetchStatus() {
    fetch('/api/data')
        .then(response => response.json())
        .then(data => {
            // Update vacant slots count
            const vacant = data.vacant;
            const statusText = document.getElementById('status-text');

            if (vacant === 0) {
                    statusText.textContent = "All slots occupied.";
                } else {
                    statusText.textContent = `${vacant}`;
                }

            // Update message only if changed    
            if (data.message !== previousState.message) {
                document.getElementById('message-box').textContent = data.message;
                previousState.message = data.message;
            }

            // Update each tile's class only if it changed
            for (let i = 1; i <= 2; i++) {
                const slotKey = `slot${i}`;
                const newStatus = data[slotKey];
                const tile = document.getElementById(slotKey);

                if (newStatus !== previousState[slotKey]) {
                    tile.className = `tile ${newStatus}`;
                    previousState[slotKey] = newStatus;
                }
            }
        })
        .catch(error => console.error('Error fetching status:', error));
}
// Repeat every 1 second (refresh along w arduino data)
setInterval(fetchStatus, 1000);

// Initial call
fetchStatus();
