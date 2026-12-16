// Vite构建配置：开发模式代理API请求到后端服务器，构建输出到dist目录
import { defineConfig } from 'vite'
import vue from '@vitejs/plugin-vue'

export default defineConfig({
  plugins: [vue()],
  server: {
    port: 5173,
    // 开发模式代理：将/api开头的请求转发到后端Chat2ExcelServer，避免跨域
    proxy: {
      '/api': {
        target: 'http://127.0.0.1:9000',
        changeOrigin: true
      }
    }
  },
  build: {
    outDir: 'dist'
  }
})
