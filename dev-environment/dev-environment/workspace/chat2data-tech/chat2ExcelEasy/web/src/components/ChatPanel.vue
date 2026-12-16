<!-- 问答面板组件：输入问题、发送消息、SSE流式展示模型回复 -->
<script setup lang="ts">
import { ref } from 'vue'
import { ElMessage } from 'element-plus'
import { Promotion, Loading } from '@element-plus/icons-vue'
import { sendMessageStream } from '../api'

// 组件属性：fileId为空时禁止发送（注意用小驼峰fileId，模板中:file-id会自动转成小驼峰fileId）
const props = defineProps<{
    fileId: string
}>()

// 组件事件：finished在回复结束时触发，携带完整回复内容，供父组件更新分析结果区域
const emit = defineEmits<{
    (e: 'finished', reply: string): void
}>()

const question = ref("")          // 用户输入的问题
const modelReply = ref("")        // 流式接收的模型回复内容
const sending = ref(false)        // 是否正在发送中

// 发送问题：携带fileID与message调用sendMessage接口，SSE流式接收回复
const handleSend = async () => {
    // 前置校验：未上传文件或未输入问题时提示
    if (!props.fileId) {
        ElMessage.warning('请先上传Excel文件')
        return
    }
    if (!question.value.trim()) {
        ElMessage.warning('请输入问题')
        return
    }
    sending.value = true
    modelReply.value = ""
    const currentQuestion = question.value

    // 流式接收：onChunk追加增量内容实现实时渲染，结束后通知父组件
    await sendMessageStream(
        props.fileId,
        currentQuestion,
        (content) => { modelReply.value += content },
        () => {
            sending.value = false
            emit('finished', modelReply.value)
        },
        (errorMsg) => {
            sending.value = false
            modelReply.value += `\n[错误] ${errorMsg}`
            ElMessage.error(errorMsg)
        }
    )
}

// 清空面板：由父组件通过ref调用
const clearPanel = () => {
    question.value = ""
    modelReply.value = ""
    sending.value = false
}
defineExpose({ clearPanel })
</script>

<template>
    <div class="chat-panel">
        <el-input
            v-model="question"
            type="textarea"
            :rows="3"
            placeholder="输入关于Excel数据的问题，如：分析这个Excel文件"
            :disabled="sending"
        />
        <div class="chat-actions">
            <el-button
                type="primary"
                :icon="sending ? Loading : Promotion"
                :loading="sending"
                @click="handleSend"
            >
                {{ sending ? '模型回复中...' : '发送问题' }}
            </el-button>
        </div>
        <div v-if="modelReply" class="reply-box">
            <div class="reply-title">模型回复:</div>
            <div class="reply-content">{{ modelReply }}</div>
        </div>
    </div>
</template>

<style scoped>
.chat-actions {
    margin-top: 10px;
    text-align: right;
}
.reply-box {
    margin-top: 12px;
    background: #f5f7fa;
    border-radius: 6px;
    padding: 12px;
}
.reply-title {
    font-size: 13px;
    color: #909399;
    margin-bottom: 6px;
}
.reply-content {
    font-size: 14px;
    line-height: 1.7;
    white-space: pre-wrap;
    word-break: break-all;
}
</style>
