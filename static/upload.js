const upload_progress = document.getElementById("upload-progress");
const video_upload = document.getElementById("video-upload");
const image_upload = document.getElementById("thumbnail-upload");
const chunk_size = 1024 * 1024;

function failUpload(msg) {
    upload_progress.style.backgroundColor = "var(--fail-color-fill)";
    upload_progress.style.color = "var(--fail-color-fill)";
    alert(`Video upload failed with: ${msg}`);
}

async function uploadVideo(id) {
    if(image_upload.files.length >= 1) {
        const image_file = image_upload.files[0];
        const result = await fetch(`/rsc/thumbnail/${id}`, {
            method: "PUT",
            body: image_file
        });
    }

    const video_file = video_upload.files[0],
          video_size = video_file.size;

    console.log(`Sending file with ${video_size}B with ${chunk_size}B chunks.`);
    var attempts = 0;
    chunkLoop: for(let offset = 0; offset < video_size;) {
        const video_chunk = video_file.slice(offset, offset + chunk_size);
        console.log(`Chunk size: ${video_chunk.size} at offset ${offset}`);

        try {
            const result = await fetch(`/rsc/video/${id}`, {
                method: "PUT",
                body: video_chunk,
                headers: {
                    "X-Offset" : offset,
                    "X-Last" : (offset >= video_size - chunk_size) ? "true" : "false",
                }
            });

            // Handle errors
            switch(result.status) {
            case 202:
                if(result.headers.has("X-Position")) {
                    offset = Number(result.headers.get("X-Position"));
                } else {
                    offset += chunk_size;
                }
                if(offset >= video_size - chunk_size) // upload finished, return to /account
                    window.location.replace("/account");
                console.log(`offset after upload: ${offset}`);
                break;
            case 400: // id empty or X-Offset is NaN
                failUpload("Client error, video id of X-Offset is invalid!");
                return;
            case 401:
                break chunkLoop;
            case 403: // user doesn't own video
                failUpload("The video being uploaded is not owned by the logged in user.");
                return;
            case 404:
                failUpload("The video being uploaded was not found.");
                return;
            case 409: // X-Offset too small
            case 424: // X-Offset too large
                if(result.headers.has("X-Position")) {
                    offset = Number(result.headers.get("X-Position"));
                    continue chunkLoop;
                }
            case 500:
                if(attempts++ < 3) { // re-try then exit
                    continue chunkLoop;
                }
                failUpload("The server failed too many times.");
                return;
            }
        } catch(error) {
            console.error("Error message: " + error.message);
        }

        upload_progress.setAttribute("value", (offset + 1) / video_size * 100);
    }
}
