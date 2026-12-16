<!-- 文件上传组件：选择.xlsx文件并上传到服务器，上传成功后向父组件传递fileID -->
<script setup lang="ts">
// 组件事件：uploaded在上传成功时触发，携带文件ID与文件名
const emit = defineEmits<{
    (e: 'uploaded', fileID: string, fileName: string): void
}>()

// 上传状态：控制界面提示
import { ref } from 'vue'
import { ElMessage } from 'element-plus'
import { uploadExcelFile } from '../api'
import type { UploadRequestOptions } from 'element-plus'

const uploading = ref(false)      // 是否正在上传
const uploadedName = ref("")      // 已上传的文件名

// 自定义上传逻辑：读取文件二进制内容调用上传接口
//  options: el-upload自定义请求参数，包含用户选择的文件
const handleUpload = async (options: UploadRequestOptions) => {
    const file = options.file as File
    // 校验文件格式：仅允许.xlsx文件
    if (!file.name.toLowerCase().endsWith('.xlsx')) {
        ElMessage.error('仅支持.xlsx格式文件')
        return
    }
    uploading.value = true
    try {
        const result = await uploadExcelFile(file)
        if (result.code === 200 && result.fileID) {
            // 上传成功：记录文件名并通知父组件
            uploadedName.value = file.name
            emit('uploaded', result.fileID, file.name)
            ElMessage.success(`上传成功, 文件ID=${result.fileID}`)
        } else {
            ElMessage.error(result.message || '上传失败')
        }
    } catch (err) {
        ElMessage.error(err instanceof Error ? err.message : '上传失败，请检查服务器是否运行')
    } finally {
        uploading.value = false
    }
}
</script>

<template>
    <div class="upload-area">
        <el-upload drag accept=".xlsx" :show-file-list="false" :http-request="handleUpload">
            <el-icon class="el-icon--upload"><upload-filled /></el-icon>
            <div class="el-upload__text">拖拽.xlsx文件到此处，或<em>点击选择文件</em></div>
            <template #tip>
                <div class="el-upload__tip">仅支持.xlsx格式文件</div>
            </template>
        </el-upload>
        <div v-if="uploading" class="upload-status">上传中...</div>
        <div v-else-if="uploadedName" class="upload-status success">已上传: {{ uploadedName }}</div>
    </div>
</template>

<style scoped>
.upload-area {
    text-align: center;
}
.upload-status {
    margin-top: 8px;
    font-size: 14px;
    color: #909399;
}
.upload-status.success {
    color: #67c23a;
}
</style>
