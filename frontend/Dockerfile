FROM node:26-slim AS builder

WORKDIR /frontend

#we build dependencies first, so we can avoid cache invalidation on every local file change (dependencies stay built until they change)
COPY package.json package-lock.json ./
RUN npm ci
COPY . .
RUN npm run build

FROM nginx:1.31.1-alpine

COPY --from=builder /frontend/dist/ /usr/share/nginx/html/
COPY /nginx/default.conf /etc/nginx/conf.d/default.conf
