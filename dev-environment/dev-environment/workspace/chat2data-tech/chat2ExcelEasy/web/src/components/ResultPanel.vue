<!-- 分析结果组件：展示EXCEL数据序列化结果与模型回复详细内容 -->
<script setup lang="ts">
// 组件属性：excelData为数据序列化结果，reply为模型回复详细内容
const props = defineProps<{
    excelData: string
    reply: string
}>()

// 空状态判断：两个内容都为空时展示占位提示
const isEmpty = (): boolean => !props.excelData && !props.reply
</script>

<template>
    <div class="result-panel">
        <el-empty v-if="isEmpty()" description="暂无分析结果" :image-size="80" />
        <template v-else>
            <div v-if="excelData" class="result-section">
                <div class="section-title">EXCEL数据序列化结果:</div>
                <pre class="excel-data">{{ excelData }}</pre>
            </div>
            <div v-if="reply" class="result-section">
                <div class="section-title">模型回复详细内容:</div>
                <pre class="reply-detail">{{ reply }}</pre>
            </div>
        </template>
    </div>
</template>

<style scoped>
.result-section {
    margin-bottom: 14px;
}
.section-title {
    font-size: 13px;
    color: #909399;
    margin-bottom: 6px;
}
.excel-data,
.reply-detail {
    background: #f5f7fa;
    border-radius: 6px;
    padding: 12px;
    font-size: 13px;
    line-height: 1.6;
    white-space: pre-wrap;
    word-break: break-all;
    margin: 0;
    max-height: 260px;
    overflow-y: auto;
}
</style>
