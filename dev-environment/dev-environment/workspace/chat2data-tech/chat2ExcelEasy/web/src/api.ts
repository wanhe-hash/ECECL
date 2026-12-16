// 后端接口返回数据类型与API封装：统一管理接口地址与请求逻辑

// 接口基地址：开发模式下为空字符串（走Vite代理避免跨域），部署后可改为后端地址如"http://127.0.0.1:9000"
export const apiBaseUrl = ""

// 上传文件接口响应
export interface UploadResponse {
    code: number          // 状态码：200成功，500失败
    message?: string      // 提示信息
    fileID?: string       // 文件ID，后续接口凭此ID访问文件
    filePath?: string     // 文件在服务器上的保存路径
}

// 获取worksheet名称接口响应
export interface WorksheetsResponse {
    code: number              // 状态码
    message?: string          // 错误信息
    worksheets?: string[]     // 所有worksheet名称列表
}

// 发送消息SSE数据块
export interface SseMessage {
    content: string   // 模型回复的增量内容
}

// 通用错误响应
export interface ErrorResponse {
    code: number      // 状态码：500失败
    message: string   // 错误信息
}

// 上传EXCEL文件：将文件二进制内容POST到服务器，返回fileID
//  file: 用户选择的.xlsx文件
export async function uploadExcelFile(file: File): Promise<UploadResponse> {
    const response = await fetch(`${apiBaseUrl}/api/UploadFile?filename=${encodeURIComponent(file.name)}`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/octet-stream' },
        body: file
    })
    return response.json()
}

// 获取指定文件的所有worksheet名称
//  fileID: 上传接口返回的文件ID
export async function getWorksheetNames(fileID: string): Promise<WorksheetsResponse> {
    const response = await fetch(`${apiBaseUrl}/api/GetWorksheets?fileID=${encodeURIComponent(fileID)}`)
    return response.json()
}

// 解析指定worksheet的所有数据，返回CSV格式字符串（行间换行、字段间逗号、第一行为标题）
//  fileID: 文件ID
//  worksheetName: worksheet名称
export async function parseWorksheetData(fileID: string, worksheetName: string): Promise<string> {
    const response = await fetch(
        `${apiBaseUrl}/api/ParseWorksheet?fileID=${encodeURIComponent(fileID)}&worksheetName=${encodeURIComponent(worksheetName)}`
    )
    if (!response.ok) {
        const error = await response.json() as ErrorResponse
        throw new Error(error.message || '解析worksheet数据失败')
    }
    return response.text()
}

// 发送消息并流式接收SSE回复：POST请求EventSource不支持，使用fetch+ReadableStream解析
//  fileID:  文件ID
//  message: 用户问题
//  onChunk: 收到增量内容的回调
//  onDone:  收到结束标记的回调
//  onError: 发生错误的回调
export async function sendMessageStream(
    fileID: string,
    message: string,
    onChunk: (content: string) => void,
    onDone: () => void,
    onError: (errorMsg: string) => void
): Promise<void> {
    try {
        const response = await fetch(`${apiBaseUrl}/api/sendMessage`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ fileId: fileID, message: message })
        })

        // 非200状态码：返回JSON错误信息
        if (!response.ok || !response.body) {
            const error = await response.json().catch(() => ({ message: '服务器响应异常' })) as ErrorResponse
            onError(error.message || '发送消息失败')
            return
        }

        // 读取SSE流：按SSE格式解析，数据块之间以空行分隔
        const reader = response.body.getReader()
        const decoder = new TextDecoder('utf-8')
        let buffer = ""

        while (true) {
            const { done, value } = await reader.read()
            if (done) break
            buffer += decoder.decode(value, { stream: true })

            // 按空行拆分完整事件块
            const blocks = buffer.split("\n\n")
            // 最后一段可能是不完整事件，留在缓冲区等待下次数据
            buffer = blocks.pop() || ""

            for (const block of blocks) {
                // 解析事件块的event与data行
                let eventName = ""
                let data = ""
                for (const line of block.split("\n")) {
                    if (line.startsWith("event: ")) {
                        eventName = line.slice(7).trim()
                    } else if (line.startsWith("data: ")) {
                        data = line.slice(6)
                    }
                }
                // message事件：解析JSON提取增量回复内容
                if (eventName === "message") {
                    try {
                        const sseMessage = JSON.parse(data) as SseMessage
                        onChunk(sseMessage.content)
                    } catch {
                        // JSON解析失败时直接输出原始内容
                        onChunk(data)
                    }
                } else if (eventName === "end" && data === "[DONE]") {
                    // end事件：流结束标记
                    onDone()
                    return
                }
            }
        }
        // 流正常结束但未收到end标记，同样视为完成
        onDone()
    } catch (err) {
        onError(err instanceof Error ? err.message : '网络请求失败')
    }
}
