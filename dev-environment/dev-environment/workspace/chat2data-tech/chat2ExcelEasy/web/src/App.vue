<!-- 应用根组件：组织文件上传、问答、分析结果三个区域，管理fileID等全局状态 -->
<script setup lang="ts">
import { ref, onMounted } from 'vue'
import { ElMessage } from 'element-plus'
import { Delete } from '@element-plus/icons-vue'
import FileUpload from './components/FileUpload.vue'
import ChatPanel from './components/ChatPanel.vue'
import ResultPanel from './components/ResultPanel.vue'
import { getWorksheetNames, parseWorksheetData } from './api'

// 全局状态：文件ID、文件名、数据序列化结果、模型回复详情
const fileID = ref("")            // 上传成功后服务器返回的文件ID
const fileName = ref("")          // 已上传文件名
const excelData = ref("")         // EXCEL数据序列化结果
const reply = ref("")             // 模型回复详细内容
const chatPanelRef = ref<InstanceType<typeof ChatPanel>>()  // 问答面板组件引用，用于清空

// 将fileID与文件名保存到localStorage，页面刷新后不丢失
//  id: 文件ID
//  name: 文件名
const saveFileState = (id: string, name: string) => {
    localStorage.setItem('chat2e_fileID', id)
    localStorage.setItem('chat2e_fileName', name)
}

// 清空localStorage中的文件状态
const clearFileState = () => {
    localStorage.removeItem('chat2e_fileID')
    localStorage.removeItem('chat2e_fileName')
}

// 页面加载时恢复文件状态：从localStorage读取fileID并校验服务器端是否仍有效
//  （后端重启会导致映射失效，此时清空状态并提示重新上传）
onMounted(async () => {
    const savedFileID = localStorage.getItem('chat2e_fileID')
    const savedFileName = localStorage.getItem('chat2e_fileName')
    if (!savedFileID) return
    try {
        const result = await getWorksheetNames(savedFileID)
        if (result.code === 200) {
            // fileID仍有效：恢复状态并重新加载数据展示
            fileID.value = savedFileID
            fileName.value = savedFileName || ""
            await loadExcelData(savedFileID)
        } else {
            // fileID已失效（如服务器重启）：清空并提示
            clearFileState()
            ElMessage.warning('之前上传的文件已失效(服务器已重启), 请重新上传')
        }
    } catch {
        // 服务器不可达：保留fileID，等服务器恢复后仍可用
        fileID.value = savedFileID
        fileName.value = savedFileName || ""
    }
})


// 文件上传成功回调：保存fileID并自动解析数据填充分析结果区域
//  newFileID: 上传接口返回的文件ID
//  newFileName: 上传的文件名
const handleUploaded = async (newFileID: string, newFileName: string) => {
    fileID.value = newFileID
    fileName.value = newFileName
    excelData.value = ""
    reply.value = ""
    saveFileState(newFileID, newFileName)
    await loadExcelData(newFileID)
}

// 加载EXCEL数据序列化结果：获取所有worksheet名称并逐个解析拼接
//  targetFileID: 要解析的文件ID
const loadExcelData = async (targetFileID: string) => {
    try {
        // 获取所有worksheet名称
        const result = await getWorksheetNames(targetFileID)
        if (result.code !== 200 || !result.worksheets || result.worksheets.length === 0) {
            ElMessage.warning(result.message || '未获取到worksheet数据')
            return
        }
        // 逐个解析worksheet并拼接，每个sheet前标注名称便于阅读
        const sections: string[] = []
        for (const name of result.worksheets) {
            const data = await parseWorksheetData(targetFileID, name)
            sections.push(`[worksheet: ${name}]\n${data}`)
        }
        excelData.value = sections.join("\n")
    } catch (err) {
        ElMessage.error(err instanceof Error ? err.message : '解析Excel数据失败')
    }
}

// 回复完成回调：更新分析结果区域的模型回复详细内容
//  finalReply: 流式接收完毕的完整回复
const handleReplyFinished = (finalReply: string) => {
    reply.value = finalReply
}

// 清空所有操作：重置全部页面状态
const handleClearAll = () => {
    fileID.value = ""
    fileName.value = ""
    excelData.value = ""
    reply.value = ""
    clearFileState()
    chatPanelRef.value?.clearPanel()
    ElMessage.success('已清空所有操作')
}
</script>

<template>
    <div class="app-container">
        <el-header class="app-header">
            <div class="app-title">chat2ExcelEasy - Excel智能分析</div>
            <el-button type="danger" plain :icon="Delete" @click="handleClearAll">清空所有操作</el-button>
        </el-header>

        <el-main class="app-main">
            <el-row :gutter="16">
                <!-- 左侧：上传与问答 -->
                <el-col :span="12">
                    <el-card shadow="hover" class="panel-card">
                        <template #header>
                            <span>1. 上传Excel文件</span>
                        </template>
                        <FileUpload @uploaded="handleUploaded" />
                    </el-card>
                    <el-card shadow="hover" class="panel-card">
                        <template #header>
                            <span>2. 输入问题并发送</span>
                        </template>
                        <ChatPanel ref="chatPanelRef" :file-id="fileID" @finished="handleReplyFinished" />
                    </el-card>
                </el-col>

                <!-- 右侧：分析结果 -->
                <el-col :span="12">
                    <el-card shadow="hover" class="panel-card result-card">
                        <template #header>
                            <span>3. 分析结果</span>
                            <el-tag v-if="fileName" size="small" class="file-tag">{{ fileName }}</el-tag>
                        </template>
                        <ResultPanel :excel-data="excelData" :reply="reply" />
                    </el-card>
                </el-col>
            </el-row>
        </el-main>
    </div>
</template>

<style scoped>
.app-container {
    min-height: 100vh;
    background: #f0f2f5;
}
.app-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    background: #fff;
    box-shadow: 0 1px 4px rgba(0, 0, 0, 0.08);
}
.app-title {
    font-size: 18px;
    font-weight: 600;
    color: #303133;
}
.app-main {
    max-width: 1280px;
    margin: 0 auto;
}
.panel-card {
    margin-bottom: 16px;
}
.result-card {
    min-height: 200px;
}
.file-tag {
    margin-left: 8px;
}
</style>
